#pragma once
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>

struct AimConfig {
    float yawSensitivity = 0.08f;
    float pitchSensitivity = 0.06f;
    float maximumYaw = 35.0f;
    float minimumElevation = 0.0f;
    float maximumElevation = 35.0f;
    float contactSpeed = 0.65f;
    float maximumContactOffset = 0.65f;
};

class AimController {
public:
    explicit AimController(
        const AimConfig& config = AimConfig{})
        : config(config) {}

    void begin(GLFWwindow* window,float elevation) {
        active = true;
        yaw = 0.0f;
        pitch = elevation;
        contact = glm::vec2(0.0f);
        synchronizeMouse(window);
    }

    void end() {
        active = false;
    }

    void synchronizeMouse(GLFWwindow* window) {
        glfwGetCursorPos(window,&lastX,&lastY);
    }

    void update(GLFWwindow* window,float dt) {
        if (!active) return;

        double x,y;
        glfwGetCursorPos(window,&x,&y);

        float dx = static_cast<float>(x-lastX);
        float dy = static_cast<float>(lastY-y);

        lastX = x;
        lastY = y;

        yaw = std::clamp(
            yaw-dx*config.yawSensitivity,
            -config.maximumYaw,
            config.maximumYaw);

        pitch = std::clamp(
            pitch+dy*config.pitchSensitivity,
            config.minimumElevation,
            config.maximumElevation);

        glm::vec2 movement(0.0f);

        if (glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS)
            movement.x -= 1.0f;

        if (glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS)
            movement.x += 1.0f;

        if (glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS)
            movement.y += 1.0f;

        if (glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS)
            movement.y -= 1.0f;

        if (glm::length(movement)>0.0001f)
            contact += glm::normalize(movement)*
                config.contactSpeed*dt;

        float radius = glm::length(contact);

        if (radius>config.maximumContactOffset)
            contact *= config.maximumContactOffset/radius;

        if (glfwGetKey(window,GLFW_KEY_C)==GLFW_PRESS)
            contact = glm::vec2(0.0f);
    }

    bool isActive() const { return active; }
    float getYaw() const { return yaw; }
    float getElevation() const { return pitch; }
    glm::vec2 getContact() const { return contact; }

private:
    AimConfig config;
    bool active = false;
    float yaw = 0.0f;
    float pitch = 5.0f;
    glm::vec2 contact{0.0f};
    double lastX = 0.0;
    double lastY = 0.0;
};