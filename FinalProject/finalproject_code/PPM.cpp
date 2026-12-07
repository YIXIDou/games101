#include <fstream>
#include <vector>
#include "Scene.hpp"
#include "PPM.hpp"

inline float deg2rad(const float &deg) { return deg * M_PI / 180.0; }

namespace
{
    static Vector3f estimateDiffuseRadiance(
        const Intersection &receiver,
        const std::vector<Photon> &photons,
        float radius,
        int emitted)
    {
        Vector3f randiance(0.f);
        for (size_t i = 0; i < photons.size(); i++)
        {
            Vector3f delta = photons[i].position - receiver.coords;
            // 光子筛选
            if (dotProduct(delta, delta) > radius * radius ||            // 不在范围内的光子
                                                                         // TODO:后续切换光子图 使用 KD-Tree 后需要优化
                dotProduct(receiver.normal, photons[i].normal) < 0.9f || // 法线方向差异较大
                dotProduct(receiver.normal, photons[i].wi) <= 0)         // 不是从正面飞来的光子
            {
                continue;
            }
            randiance += photons[i].flux * (receiver.m->Kd / M_PI);
            // TODO:将此处的 BRDF 计算改为 Material::eval()
            // 现阶段Material::eval() 也没有完全完善 之后材质类型上来了再改
        }
        return randiance / (M_PI * radius * radius * emitted);
    };

}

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
    std::ofstream csvFile("photon_hits_stage_1.csv");
    if (!csvFile.is_open())
    {
        std::cerr << "错误：无法打开 photon_hits_stage_1.csv\n";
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

bool PPM::stage_2_test_(const Scene &scene, std::vector<Vector3f> &framebuffer)
{
    float radius = 35;
    // 3.1 做一批可查询的落点
    std::vector<Photon> photons;
    std::ofstream csvFile("photon_hits_stage_2.csv");
    if (!csvFile.is_open())
    {
        std::cerr << "错误：无法打开 photon_hits_stage_2.csv\n";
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
        const Material *m = hit.m;

        if (hit.m->hasEmission())
        {
            continue;
        }

        if (m->m_type == DIFFUSE)
        {
            photons.push_back({hit.coords,
                               normalize(hit.normal),
                               -emission->ray.direction,
                               emission->weight});
        }

        csvFile << i << ',' << p.x << ',' << p.y << ',' << p.z << ','
                << flux.x << ',' << flux.y << ',' << flux.z << ','
                << hit.distance << '\n';
    }

    int stored = photons.size();
    std::cout << "rejected:" << rejected << ','
              << "emitted:" << emitted << ','
              << "misses:" << misses << ','
              << "hits:" << hits << ","
              << "stored:" << stored << '\n';
    if (emitted == 0)
    {
        std::cerr << "错误:成功发射的光子数为零\n";
        return false;
    }

    csvFile.close();

    // 3.2 生成相机接收点
    float scale = tan(deg2rad(scene.fov * 0.5));
    float imageAspectRatio = scene.width / (float)scene.height;
    // 摄像机位置
    Vector3f eye_pos(278, 273, -800);
    int m = 0;
    std::vector<int> m_DIFFUSE = {};
    for (uint32_t j = 0; j < scene.height; ++j)
    {
        for (uint32_t i = 0; i < scene.width; ++i)
        {
            // generate primary ray direction
            float x = (2 * (i + 0.5) / (float)scene.width - 1) *
                      imageAspectRatio * scale;
            float y = (1 - 2 * (j + 0.5) / (float)scene.height) * scale;

            Vector3f dir = normalize(Vector3f(-x, y, 1));
            Intersection intersection = scene.intersect(Ray(eye_pos, dir));
            if (!intersection.happened)
            {
                framebuffer[m] += Vector3f(0.f);
                m++;
                continue;
            }
            if (intersection.m->hasEmission())
            {
                framebuffer[m] += intersection.m->getEmission();
                m++;
                continue;
            }
            if (intersection.m->m_type == DIFFUSE)
            {

                // 3.3 实现线性聚集与出图
                const Vector3f &p = intersection.coords;
                const Vector3f &n = intersection.normal.normalized();
                const Material *material = intersection.m;
                const Vector3f &wo = -dir;
                framebuffer[m] = estimateDiffuseRadiance(intersection, photons, radius, emitted);
                m++;
                continue;
            }
            m++;
        }
    }

    FILE *fp = fopen("binary.ppm", "wb");
    if (!fp)
    {
        std::cerr << "错误：无法打开 binary.ppm\n";
        return false;
    }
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

    return csvFile.good();
}
