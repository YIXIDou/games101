#include <fstream>
#include <vector>
#include <string>
#include "Scene.hpp"
#include "PhotonMap.hpp"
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
        const Vector3f kd_PI = receiver.m->Kd / M_PI;
        const float r_2 = radius * radius;
        for (size_t i = 0; i < photons.size(); i++)
        {
            Vector3f delta = photons[i].position - receiver.coords;
            // 光子筛选
            if (dotProduct(delta, delta) > r_2 ||                        // 不在范围内的光子
                                                                         // TODO:后续切换光子图 使用 KD-Tree 后需要优化
                dotProduct(receiver.normal, photons[i].normal) < 0.9f || // 法线方向差异较大
                dotProduct(receiver.normal, photons[i].wi) <= 0)         // 不是从正面飞来的光子
            {
                continue;
            }
            randiance += photons[i].flux * kd_PI;
            // TODO:将此处的 BRDF 计算改为 Material::eval()
            // 现阶段Material::eval() 也没有完全完善 之后材质类型上来了再改
        }
        return randiance / (M_PI * r_2 * emitted);
    };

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

bool PPM::PPMRander(const Scene &scene, std::vector<Vector3f> &framebuffer)
{
    // 当前直接取 AABB 最大对角线长度 的 1%
    // 之后如果有需要 再根据物体远近计算radius
    const double sceneDiagonal = scene.bvh->root->bounds.DiagonalLength();
    constexpr double initialRadiusScale = 0.01;
    float radius = static_cast<float>(initialRadiusScale * sceneDiagonal);

    // 3.2 生成相机接收点
    float scale = tan(deg2rad(scene.fov * 0.5));
    float imageAspectRatio = scene.width / (float)scene.height;
    // 摄像机位置
    Vector3f eye_pos(278, 273, -800);

    size_t m = 0;
    std::vector<HitPoint> hitPoints;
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
                hitPoints.push_back(HitPoint{
                    m,
                    intersection.coords,
                    intersection.normal,
                    intersection.m->Kd, // TODO:将此处的 BRDF 计算改为 Material::eval()
                                        // 现阶段Material::eval() 也没有完全完善 之后材质类型多了再改
                    radius});
                m++;
                continue;
            }
            m++;
        }
    }

    std::cout << "hitPoints:" << hitPoints.size() << std::endl;

    // 3.1 做一批可查询的落点
    std::vector<Photon> photons;
    const size_t testTimes = 250000; // 每轮发射光子数
    const size_t maxPasses = 120;    // 迭代轮次

    int totalEmitted = 0;
    PhotonMap photonMap;
    for (size_t pass = 1; pass <= maxPasses; pass++)
    {
        std::cout << "当前光子轮次:" << pass << std::endl;
        // 4.1 发射光子
        int emitted = tracePhotonBatch(scene, testTimes, photons);
        totalEmitted += emitted;
        photonMap.reset(photons);
#pragma omp parallel for schedule(static)
        for (size_t i = 0; i < hitPoints.size(); ++i)
        {
            HitPoint &point = hitPoints[i];
            Vector3f deltaTau(0.f);
            const int M = gatherPhotons(photons, point, deltaTau, photonMap);
            updateHitPoint(point, deltaTau, M);
        }
        if (pass == 30 || pass == 60 || pass == 90 || pass == maxPasses)
        {
            if (!writeSnapshot(scene, framebuffer, hitPoints, totalEmitted, pass))
                return false;
        }
    }
    return true;
}

int PPM::tracePhotonBatch(const Scene &scene, const size_t &photonBudget, std::vector<Photon> &photons)
{
    photons.clear();
    int rejected = 0, emitted = 0;
    int maxSurfaceHits = 6;
    for (int i = 0; i < photonBudget; ++i)
    {
        const auto emission = scene.samplePhoton();
        if (!emission)
        {
            ++rejected;
            continue;
        }
        emitted++;
        tracePhotonPath(scene, emission->ray, emission->weight, photons, maxSurfaceHits);
    }
    return emitted;
}

int PPM::gatherPhotons(const std::vector<Photon> &photons, const HitPoint &hitPoint, Vector3f &deltaTau, PhotonMap &photonMap)
{
    int m = 0;
    const Vector3f kd_PI = hitPoint.Kd / M_PI;
    const float r_2 = hitPoint.radius * hitPoint.radius;
    std::vector<size_t> validPhotons = photonMap.findInRadius(photons, hitPoint.position, r_2);
    for (size_t id : validPhotons)
    {
        Vector3f delta = photons[id].position - hitPoint.position;
        // 光子筛选
        if (
            dotProduct(hitPoint.normal, photons[id].normal) < 0.9f || // 法线方向差异较大
            dotProduct(hitPoint.normal, photons[id].wi) <= 0)         // 不是从正面飞来的光子
        {
            continue;
        }
        deltaTau += photons[id].flux * kd_PI;
        m++;
    }
    return m;
};

void PPM::updateHitPoint(HitPoint &hitPoint, const Vector3f &deltaTau, const int &M, const float alpha)
{
    if (M == 0)
        return;
    double N_next = hitPoint.effectiveCount + alpha * M;
    double A = N_next / (hitPoint.effectiveCount + M);
    hitPoint.radius *= sqrt(A);
    hitPoint.tau = (hitPoint.tau + deltaTau) * A;
    hitPoint.effectiveCount = N_next;
};

bool PPM::writeSnapshot(const Scene &scene, std::vector<Vector3f> &framebuffer, const std::vector<HitPoint> &hitPoints, const int &totalEmitted, const size_t &pass)
{
    for (const HitPoint &point : hitPoints)
    {
        const double area = M_PI * point.radius * point.radius;
        framebuffer[point.pixelIndex] = point.tau / (totalEmitted * area);
    }
    const std::string imageName = "binary_" + std::to_string(pass) + ".ppm";

    FILE *fp = fopen(imageName.c_str(), "wb");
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
    return true;
};

void PPM::tracePhotonPath(const Scene &scene, Ray ray, Vector3f flux, std::vector<Photon> &photons, const size_t &maxSurfaceHits)
{

    for (size_t depth = 0; depth < maxSurfaceHits; depth++)
    {
        const Intersection hit = scene.intersect(ray);
        if (!hit.happened || hit.m->hasEmission() || hit.m->m_type != DIFFUSE)
            break;
        const Vector3f normal = normalize(hit.normal);
        const Vector3f wi = -ray.direction;
        if (dotProduct(normal, wi) <= 0.0f)
            break;
        photons.push_back({hit.coords,
                           hit.normal,
                           wi,
                           flux});
        if (depth + 1 == maxSurfaceHits)
            break;
        if (depth + 1 >= 2)
        {
            constexpr float survivalProbability = 0.8f;
            if (get_random_float() >= survivalProbability)
                break;
            flux = flux / survivalProbability;
        }

        float pdf = 0.0f;
        const Vector3f nextDir = scene.sampleCosineHemisphere(normal, pdf);
        if (!(pdf > 0.0f) || !std::isfinite(pdf))
            break;

        flux = flux * hit.m->Kd;
        ray = Ray(hit.coords + EPSILON * normal, nextDir);
    }
};