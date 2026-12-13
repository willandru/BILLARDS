#pragma once
#include <glm/glm.hpp>

struct Ray {
    glm::vec3 origin;
    glm::vec3 direction;
};

namespace Interaction {
    Ray cameraRay(const glm::mat4& view);

    bool intersectBox(const Ray& ray,
        const glm::vec3& minimum,
        const glm::vec3& maximum,
        float maxDistance,float& distance);
}