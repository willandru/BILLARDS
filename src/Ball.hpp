#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <vector>

struct Ball {
    int id = 0;
    int number = 0;
    float radius = 0.0f;
    float mass = 0.0f;

    glm::vec3 color{1.0f};
    glm::vec3 position{0.0f};
    glm::vec3 velocity{0.0f};
    glm::vec3 angularVelocity{0.0f};
    glm::quat orientation{1.0f,0.0f,0.0f,0.0f};

    bool striped = false;
    bool active = true;

    float getInertia() const;
};

namespace BallFactory {
    std::vector<Ball> threeCushion(const glm::vec3& origin,float height);
    std::vector<Ball> eightBall(const glm::vec3& origin,float height);
}