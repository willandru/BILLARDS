#pragma once
#include <glm/glm.hpp>
#include <vector>

struct AABB {
    glm::vec2 min;
    glm::vec2 max;
};

class Collision {
public:
    Collision(float width, float length, float radius);
    void addObstacle(const glm::vec2& center, const glm::vec2& size);
    glm::vec3 resolve(const glm::vec3& previous, const glm::vec3& desired) const;

private:
    float width, length, radius;
    std::vector<AABB> obstacles;
    bool blocked(const glm::vec2& position) const;
};