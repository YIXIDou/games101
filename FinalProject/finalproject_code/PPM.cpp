#include <fstream>
#include "Scene.hpp"
#include "PPM.hpp"

void PPM::PPMRander(const Scene &scene, std::vector<Vector3f> &framebuffer)
{
    FILE *fp = fopen("binary.ppm", "wb");
    (void)fprintf(fp, "P6\n%d %d\n255\n", scene.width, scene.height);
    for (auto i = 0; i < scene.height * scene.width; ++i)
    {
        static unsigned char color[3];
        color[0] = (unsigned char)(255 * std::pow(clamp(0, 1, framebuffer[i].x), 0.6f));
        color[1] = (unsigned char)(255 * std::pow(clamp(0, 1, framebuffer[i].y), 0.6f));
        color[2] = (unsigned char)(255 * std::pow(clamp(0, 1, framebuffer[i].z), 0.6f));
        fwrite(color, 1, 3, fp);
    }
    fclose(fp);
}

bool PPM::stage_1_test_(const Scene &scene)
{
    std::ofstream csvFile("photon_hits.csv");
    if (!csvFile.is_open())
    {
        std::cerr << "错误：无法打开 photon_hits.csv\n";
        return false;
    }

    csvFile << "id,x,y,z,flux_r,flux_g,flux_b,t\n";

    const int testTimes = 10000;
    int rejected = 0, emitted = 0, misses = 0, hits = 0;
    for (int i = 0; i < testTimes; ++i)
    {
        const auto emission = scene.samplePhoton();
        if (!emission)
        {
            ++rejected;
            continue;
        }
        ++emitted;

        const Intersection hit = scene.intersect(emission->ray);
        if (!hit.happened)
        {
            ++misses;
            continue;
        }
        ++hits;

        const Vector3f &p = hit.coords;
        const Vector3f &flux = emission->weight;
        csvFile << i << ',' << p.x << ',' << p.y << ',' << p.z << ','
                << flux.x << ',' << flux.y << ',' << flux.z << ','
                << hit.distance << '\n';
    }

    std::cout << "rejected:" << rejected << ','
              << "emitted:" << emitted << ','
              << "misses:" << misses << ','
              << "hits:" << hits << '\n';
    csvFile.close();
    return csvFile.good();
}
