#include "Interaction.hpp"
#include <glm/gtc/matrix_inverse.hpp>
#include <algorithm>
#include <cmath>

namespace Interaction {

Ray cameraRay(const glm::mat4& view) {
    glm::mat4 world = glm::inverse(view);

    return {
        glm::vec3(world[3]),
        glm::normalize(-glm::vec3(world[2]))
    };
}

bool intersectBox(const Ray& ray,
    const glm::vec3& minimum,
    const glm::vec3& maximum,
    float maxDistance,float& distance) {

    float tMin = 0.0f;
    float tMax = maxDistance;

    for (int axis=0;axis<3;++axis) {
        float origin = ray.origin[axis];
        float direction = ray.direction[axis];

        if (std::abs(direction)<1e-7f) {
            if (origin<minimum[axis] || origin>maximum[axis])
                return false;

            continue;
        }

        float t1 = (minimum[axis]-origin)/direction;
        float t2 = (maximum[axis]-origin)/direction;

        if (t1>t2) std::swap(t1,t2);

        tMin = std::max(tMin,t1);
        tMax = std::min(tMax,t2);

        if (tMin>tMax) return false;
    }

    distance = tMin;
    return true;
}

}