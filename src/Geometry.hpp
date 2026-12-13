#pragma once
#include "Mesh.hpp"

struct Material {
    glm::vec3 color;
    float specular = 0.1f;
    float shininess = 16.0f;
};

namespace Geometry {
    void addTriangle(MeshData& mesh, const glm::vec3& a,
        const glm::vec3& b, const glm::vec3& c, const Material& material);

    void addQuad(MeshData& mesh, const glm::vec3& a,
        const glm::vec3& b, const glm::vec3& c,
        const glm::vec3& d, const Material& material);

    void addBox(MeshData& mesh, const glm::vec3& center,
        const glm::vec3& size, const Material& material);

    void addBeveledBox(MeshData& mesh, const glm::vec3& center,
        const glm::vec3& size, float bevel, const Material& material);

    void addCylinder(MeshData& mesh, const glm::vec3& center,
        float radius, float height, int segments, const Material& material);

    void addCushion(MeshData& mesh, const glm::vec3& start,
        const glm::vec3& end, const glm::vec3& outward,
        float width, float height, const Material& material);
}