#pragma once

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera
{
public:
    Camera();

    void update(
        GLFWwindow* window,
        float deltaTime
    );

    glm::mat4 getViewMatrix() const;

    glm::mat4 getProjectionMatrix(
        float aspectRatio
    ) const;

    glm::vec3 getPosition() const;

private:
    glm::vec3 position;

    glm::vec3 front;
    glm::vec3 right;
    glm::vec3 up;

    glm::vec3 worldUp{
        0.0f, 1.0f, 0.0f
    };

    float yaw = -90.0f;
    float pitch = -15.0f;
    float roll = 0.0f;

    float movementSpeed = 1.4f;
    float mouseSensitivity = 0.10f;

    float fieldOfView = 60.0f;

    float standingHeight = 1.65f;
    float crouchingHeight = 0.95f;

    float targetHeight = 1.65f;
    float targetRoll = 0.0f;

    double lastMouseX = 0.0;
    double lastMouseY = 0.0;

    bool firstMouse = true;

    void processMouse(GLFWwindow* window);

    void processKeyboard(
        GLFWwindow* window,
        float deltaTime
    );

    void updateVectors();
};