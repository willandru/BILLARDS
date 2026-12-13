#include "Collision.hpp"
#include <algorithm>
#include <cmath>

Collision::Collision(float width, float length, float radius)
    : width(width), length(length), radius(radius) {}

void Collision::addObstacle(const glm::vec2& center, const glm::vec2& size) {
    obstacles.push_back({center - size * 0.5f, center + size * 0.5f});
}

bool Collision::blocked(const glm::vec2& p) const {
    for (const auto& box : obstacles) {
        glm::vec2 nearest = glm::clamp(p, box.min, box.max);
        glm::vec2 delta = p - nearest;
        if (glm::dot(delta, delta) < radius * radius)
            return true;
    }
    return false;
}

glm::vec3 Collision::resolve(const glm::vec3& previous, const glm::vec3& desired) const {
    glm::vec2 position(previous.x, previous.z);
    glm::vec2 target(desired.x, desired.z);
    glm::vec2 limit(width * 0.5f - radius, length * 0.5f - radius);
    target = glm::clamp(target, -limit, limit);

    glm::vec2 displacement = target - position;
    int steps = std::max(1, static_cast<int>(
        std::ceil(glm::length(displacement) / (radius * 0.25f))));
    glm::vec2 step = displacement / static_cast<float>(steps);

    for (int i = 0; i < steps; ++i) {
        glm::vec2 candidate = position + glm::vec2(step.x, 0.0f);
        if (!blocked(candidate)) position.x = candidate.x;

        candidate = position + glm::vec2(0.0f, step.y);
        if (!blocked(candidate)) position.y = candidate.y;
    }
    return {position.x, desired.y, position.y};
}