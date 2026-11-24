//
// Created by goksu on 2/25/20.
//

#include <fstream>
#include <atomic>
#include <exception>
#include <mutex>
#include <stdexcept>
#include <thread>
#include "Scene.hpp"
#include "Renderer.hpp"

inline float deg2rad(const float &deg) { return deg * M_PI / 180.0; }

const float EPSILON = 0.00001;

// The main render function. This where we iterate over all pixels in the image,
// generate primary rays and cast these rays into the scene. The content of the
// framebuffer is saved to a file.
void Renderer::Render(const Scene &scene, const RenderOptions& options)
{
    if (scene.width <= 0 || scene.height <= 0 || options.spp <= 0)
        throw std::invalid_argument("Width, height and SPP must be positive.");
    std::vector<Vector3f> framebuffer(static_cast<std::size_t>(scene.width) * scene.height);

    float scale = tan(deg2rad(scene.fov * 0.5));
    float imageAspectRatio = scene.width / (float)scene.height;
    Vector3f eye_pos(278, 273, -800);
    unsigned int threadCount = options.threads;
    if (threadCount == 0)
        threadCount = std::max(1u, std::thread::hardware_concurrency());
    threadCount = std::min(threadCount, static_cast<unsigned int>(scene.height));
    std::cout << "Resolution: " << scene.width << "x" << scene.height << "\n"
              << "SPP: " << options.spp << "\n"
              << "Threads: " << threadCount << "\n"
              << "Seed: " << options.seed << "\n"
              << "Output: " << options.output << "\n";

    std::atomic<int> nextRow{0};
    std::atomic<bool> cancelled{false};
    std::mutex progressMutex;
    int completedRows = 0;
    std::exception_ptr error;
    const int progressStep = std::max(1, scene.height / 100);

    auto renderRows = [&]() {
      try {
        while (!cancelled.load(std::memory_order_relaxed)) {
          const int j = nextRow.fetch_add(1, std::memory_order_relaxed);
          if (j >= scene.height) break;
          // A row always gets the same stream, regardless of its worker/order.
          seed_random_generator(options.seed + static_cast<std::uint32_t>(j) * 0x9e3779b9u);
          for (int i = 0; i < scene.width; ++i) {
            // generate primary ray direction
            float x = (2 * (i + 0.5) / (float)scene.width - 1) *
                      imageAspectRatio * scale;
            float y = (1 - 2 * (j + 0.5) / (float)scene.height) * scale;

            Vector3f dir = normalize(Vector3f(-x, y, 1));
            Vector3f color(0.0f);
            for (int k = 0; k < options.spp; k++)
            {
                color += scene.castRay(Ray(eye_pos, dir), 0);
            }
            framebuffer[static_cast<std::size_t>(j) * scene.width + i] = color / options.spp;
          }
          std::lock_guard<std::mutex> lock(progressMutex);
          ++completedRows;
          if (completedRows % progressStep == 0 || completedRows == scene.height)
              UpdateProgress(completedRows / static_cast<float>(scene.height));
        }
      } catch (...) {
        cancelled.store(true, std::memory_order_relaxed);
        std::lock_guard<std::mutex> lock(progressMutex);
        if (!error) error = std::current_exception();
      }
    };

    std::vector<std::thread> workers;
    workers.reserve(threadCount);
    try {
        for (unsigned int i = 0; i < threadCount; ++i)
            workers.emplace_back(renderRows);
    } catch (...) {
        cancelled.store(true, std::memory_order_relaxed);
        for (auto& worker : workers) worker.join();
        throw;
    }
    for (auto& worker : workers) worker.join();
    if (error) std::rethrow_exception(error);
    std::cout << '\n';

    // save framebuffer to file
    std::ofstream output(options.output, std::ios::binary);
    if (!output) throw std::runtime_error("Cannot open output: " + options.output);
    output << "P6\n" << scene.width << ' ' << scene.height << "\n255\n";
    for (const auto& pixel : framebuffer)
    {
        if (!std::isfinite(pixel.x) || !std::isfinite(pixel.y) || !std::isfinite(pixel.z))
            throw std::runtime_error("Non-finite pixel encountered; render is invalid.");
        unsigned char color[3];
        color[0] = (unsigned char)(255 * std::pow(clamp(0, 1, pixel.x), 0.6f));
        color[1] = (unsigned char)(255 * std::pow(clamp(0, 1, pixel.y), 0.6f));
        color[2] = (unsigned char)(255 * std::pow(clamp(0, 1, pixel.z), 0.6f));
        output.write(reinterpret_cast<const char*>(color), 3);
    }
    output.close();
    if (!output) throw std::runtime_error("Failed writing output: " + options.output);
    std::cout << "Finite pixels: " << framebuffer.size() << "/" << framebuffer.size() << "\n";
}
