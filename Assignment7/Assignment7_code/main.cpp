#include "Renderer.hpp"
#include "Scene.hpp"
#include "Triangle.hpp"
#include "Sphere.hpp"
#include "Vector.hpp"
#include "global.hpp"
#include <chrono>
#include <string>
#include <iomanip>
#include <limits>
#include <stdexcept>

// In the main function of the program, we create the scene (create objects and
// lights) as well as set the options for the render (image width and height,
// maximum recursion depth, field-of-view, etc.). We then call the render
// function().
int main(int argc, char** argv)
{
  try {
    bool checkEnvironment = false;
    RenderOptions options;
    int width = 784, height = 784;
    auto number = [](const std::string& value, unsigned long long maximum, bool zeroAllowed) {
        if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos)
            throw std::invalid_argument("Expected an unsigned integer: " + value);
        auto parsed = std::stoull(value);
        if ((!zeroAllowed && parsed == 0) || parsed > maximum)
            throw std::invalid_argument("Numeric argument out of range: " + value);
        return parsed;
    };
    for (int i = 1; i < argc; ++i)
    {
        std::string argument = argv[i];
        if (argument == "--check-environment") { checkEnvironment = true; continue; }
        if (argument == "--help") {
            std::cout << "Usage: RayTracing [--check-environment] [--spp N] [--threads N]\n"
                         "                  [--width N] [--height N] [--seed N] [--output file.ppm]\n"
                         "Defaults: 784x784, 128 SPP, automatic thread count, seed 10107.\n";
            return 0;
        }
        if (argument != "--spp" && argument != "--threads" && argument != "--width" &&
            argument != "--height" && argument != "--seed" && argument != "--output")
            throw std::invalid_argument("Unknown option: " + argument);
        if (++i >= argc) throw std::invalid_argument("Missing value for " + argument);
        std::string value = argv[i];
        if (argument == "--spp") options.spp = static_cast<int>(number(value, std::numeric_limits<int>::max(), false));
        else if (argument == "--threads") options.threads = static_cast<unsigned int>(number(value, std::numeric_limits<unsigned int>::max(), true));
        else if (argument == "--width") width = static_cast<int>(number(value, std::numeric_limits<int>::max(), false));
        else if (argument == "--height") height = static_cast<int>(number(value, std::numeric_limits<int>::max(), false));
        else if (argument == "--seed") options.seed = static_cast<std::uint32_t>(number(value, std::numeric_limits<std::uint32_t>::max(), true));
        else {
            if (value.empty()) throw std::invalid_argument("Output path cannot be empty.");
            options.output = value;
        }
    }

    Scene scene(width, height);

    Material* red = new Material(DIFFUSE, Vector3f(0.0f));
    red->Kd = Vector3f(0.63f, 0.065f, 0.05f);
    Material* green = new Material(DIFFUSE, Vector3f(0.0f));
    green->Kd = Vector3f(0.14f, 0.45f, 0.091f);
    Material* white = new Material(DIFFUSE, Vector3f(0.0f));
    white->Kd = Vector3f(0.725f, 0.71f, 0.68f);
    Material* light = new Material(DIFFUSE, (8.0f * Vector3f(0.747f+0.058f, 0.747f+0.258f, 0.747f) + 15.6f * Vector3f(0.740f+0.287f,0.740f+0.160f,0.740f) + 18.4f *Vector3f(0.737f+0.642f,0.737f+0.159f,0.737f)));
    light->Kd = Vector3f(0.65f);

    MeshTriangle floor("../models/cornellbox/floor.obj", white);
    MeshTriangle shortbox("../models/cornellbox/shortbox.obj", white);
    MeshTriangle tallbox("../models/cornellbox/tallbox.obj", white);
    MeshTriangle left("../models/cornellbox/left.obj", red);
    MeshTriangle right("../models/cornellbox/right.obj", green);
    MeshTriangle light_("../models/cornellbox/light.obj", light);

    scene.Add(&floor);
    scene.Add(&shortbox);
    scene.Add(&tallbox);
    scene.Add(&left);
    scene.Add(&right);
    scene.Add(&light_);

    scene.buildBVH();

    if (checkEnvironment)
    {
        const MeshTriangle* meshes[] = {
            &floor, &shortbox, &tallbox, &left, &right, &light_};
        size_t triangleCount = 0;
        for (const auto* mesh : meshes)
        {
            if (mesh->triangles.empty() || mesh->bvh == nullptr ||
                mesh->bvh->root == nullptr)
            {
                std::cerr << "Environment check failed: empty mesh or BVH.\n";
                return 1;
            }
            triangleCount += mesh->triangles.size();
        }
        if (scene.bvh == nullptr || scene.bvh->root == nullptr)
        {
            std::cerr << "Environment check failed: missing scene BVH.\n";
            return 1;
        }
        std::cout << "Environment check passed: " << scene.objects.size()
                  << " meshes, " << triangleCount << " triangles.\n"
                  << "Rendering and intersection tests were not executed.\n";
        return 0;
    }

    Renderer r;

    auto start = std::chrono::steady_clock::now();
    r.Render(scene, options);
    auto stop = std::chrono::steady_clock::now();

    std::cout << "Render complete: \n";
    std::cout << std::fixed << std::setprecision(3)
              << "Elapsed seconds: " << std::chrono::duration<double>(stop - start).count() << "\n";

    return 0;
  } catch (const std::exception& error) {
    std::cerr << "Error: " << error.what() << '\n';
    return 1;
  }
}
