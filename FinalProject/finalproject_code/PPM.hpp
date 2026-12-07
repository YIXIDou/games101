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

class PPM
{
public:
    void PPMRander(const Scene &scene, std::vector<Vector3f> &framebuffer);
    bool stage_1_test_(const Scene &scene);
    bool stage_2_test_(const Scene &scene, std::vector<Vector3f> &framebuffer);

private:

};

struct PhotonHit
{
    Vector3f position;
    Vector3f baseColor;
    double distance;
};
