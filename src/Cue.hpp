#pragma once
#include "Geometry.hpp"

struct Cue {
    int id = 0;
    glm::vec3 homePosition{0.0f};
    bool held = false;

    static constexpr float length = 1.45f;
    static constexpr float mass = 0.54f;
    static constexpr float tipRadius = 0.006f;
    static constexpr float buttRadius = 0.015f;

    static void build(MeshData& mesh);
};