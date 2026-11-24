//
// Created by goksu on 2/25/20.
//
#include "Scene.hpp"

#pragma once
#include <cstdint>
#include <string>

struct RenderOptions
{
    int spp = 128;
    unsigned int threads = 0; // 0: use hardware concurrency
    std::uint32_t seed = 10107;
    std::string output = "binary.ppm";
};

struct hit_payload
{
    float tNear;
    uint32_t index;
    Vector2f uv;
    Object* hit_obj;
};

class Renderer
{
public:
    void Render(const Scene& scene, const RenderOptions& options = RenderOptions{});

private:
};
