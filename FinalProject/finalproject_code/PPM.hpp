#pragma once

#include "Scene.hpp"
#include <vector>

// 临时 之后换PhotonMap
struct Photon
{
    Vector3f position; // 首次命中的表面位置
    Vector3f normal;   // 该表面的单位法线
    Vector3f wi;       // 从落点指向光子来处，即 -ray.direction
    Vector3f flux;     // 光子到达这里时携带的 RGB 通量
};

struct HitPoint
{
    std::size_t pixelIndex; // 出图时写回哪个像素
    Vector3f position;      // 光子聚集的中心
    Vector3f normal;        // 用于筛选邻近光子
    Vector3f Kd;            // 接收表面的漫反射系数

    float radius;                // 每轮可能缩小
    double effectiveCount = 0.0; // 论文里的 N，允许小数
    Vector3f tau{0.0f};          // 经过面积校正的累计通量
};

class PPM
{
public:
    bool PPMRander(const Scene &scene, std::vector<Vector3f> &framebuffer);
    bool stage_1_test_(const Scene &scene);
    bool stage_2_test_(const Scene &scene, std::vector<Vector3f> &framebuffer);

private:
    // 发射光子 返回本轮成功发射的路径数
    int tracePhotonBatch(
        const Scene &scene,
        const size_t &photonBudget, // 本轮发射光子数
        std::vector<Photon> &photons);

    // 计算总通量 返回有效光子数
    int gatherPhotons(
        const std::vector<Photon> &photons,
        const HitPoint &hitPoint,
        Vector3f &deltaTau // 返回的总通量
    );

    // 维护目标 hitPoint 的 tau, radius 和 N
    void updateHitPoint(
        HitPoint &hitPoint,       // 目标 hitPoint
        const Vector3f &deltaTau, // 当前轮次接收到的通量
        const int &M,             // 当前轮次接收到的光子数
        const float alpha = 0.7f  // 论文中的 α 用于决定保留/丢弃多少光子
    );

    bool writeSnapshot(
        const Scene &scene,
        std::vector<Vector3f> &framebuffer,
        const std::vector<HitPoint> &hitPoints,
        const int &totalEmitted,
        const size_t &pass);

    // 追踪单条光子路径
    void tracePhotonPath(
        const Scene &scene,
        Ray ray,
        Vector3f flux,
        std::vector<Photon> &photons,
        const size_t &maxSurfaceHits = 3);
};