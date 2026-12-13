#pragma once
#include "Geometry.hpp"
#include "Table.hpp"
#include <vector>

struct Chalk {
    int id = 0;
    glm::vec3 position{0.0f};
    bool held = false;

    static constexpr float size = 0.023f;

    static void build(MeshData& mesh);

    static std::vector<Chalk> create(
        const glm::vec3& caromPosition,float caromHeight,
        const glm::vec3& poolPosition,float poolHeight);
};

struct ChalkSurface {
    glm::vec2 minimum;
    glm::vec2 maximum;
    float height;

    bool contains(const glm::vec3& point,float margin) const;
};

namespace ChalkPlacement {
    std::vector<ChalkSurface> createSurfaces(
        const glm::vec3& origin,const TableConfig& config);
}