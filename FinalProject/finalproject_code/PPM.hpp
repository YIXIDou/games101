#pragma once

#include "Scene.hpp"

class PPM
{
public:
    void PPMRander(const Scene &scene, std::vector<Vector3f> &framebuffer);
    bool stage_1_test_(const Scene &scene);

private:
};

struct PhotonHit
{
    Vector3f position;
    Vector3f baseColor;
    double distance;
};
