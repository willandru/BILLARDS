#include "Camera.hpp"

#include <algorithm>
#include <cmath>

Camera::Camera()
    : position(0.0f, 1.65f, 4.0f)
{
    updateVectors();
}

void Camera::update(
    GLFWwindow* window,
    float deltaTime
)
{
    processMouse(window);

    updateVectors();

    processKeyboard(window, deltaTime);

    // Smooth transitions
    float alpha =
        1.0f - std::exp(-8.0f * deltaTime);

    position.y +=
        (targetHeight - position.y) * alpha;

    roll +=
        (targetRoll - roll) * alpha;

    updateVectors();
}

void Camera::processMouse(GLFWwindow* window)
{
    double mouseX;
    double mouseY;

    glfwGetCursorPos(
        window,
        &mouseX,
        &mouseY
    );

    if (firstMouse)
    {
        lastMouseX = mouseX;
        lastMouseY = mouseY;

        firstMouse = false;
        return;
    }

    float offsetX = static_cast<float>(
        mouseX - lastMouseX
    );

    float offsetY = static_cast<float>(
        lastMouseY - mouseY
    );

    lastMouseX = mouseX;
    lastMouseY = mouseY;

    yaw += offsetX * mouseSensitivity;
    pitch += offsetY * mouseSensitivity;

    pitch = std::clamp(
        pitch,
        -89.0f,
        89.0f
    );
}

void Camera::processKeyboard(
    GLFWwindow* window,
    float deltaTime
)
{
    glm::vec3 horizontalFront =
        glm::normalize(
            glm::vec3(
                front.x,
                0.0f,
                front.z
            )
        );

    glm::vec3 horizontalRight =
        glm::normalize(
            glm::cross(
                horizontalFront,
                worldUp
            )
        );

    glm::vec3 direction(0.0f);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        direction += horizontalFront;

    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        direction -= horizontalFront;

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        direction += horizontalRight;

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        direction -= horizontalRight;

    bool crouching =
        glfwGetKey(
            window,
            GLFW_KEY_LEFT_CONTROL
        ) == GLFW_PRESS;

    bool running =
        glfwGetKey(
            window,
            GLFW_KEY_LEFT_SHIFT
        ) == GLFW_PRESS;

    float speed = movementSpeed;

    if (crouching)
        speed = 0.65f;
    else if (running)
        speed = 2.5f;

    if (glm::length(direction) > 0.0f)
    {
        position +=
            glm::normalize(direction)
            * speed
            * deltaTime;
    }

    targetHeight = crouching
        ? crouchingHeight
        : standingHeight;

    targetRoll = 0.0f;

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        targetRoll += 12.0f;

    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        targetRoll -= 12.0f;
}

void Camera::updateVectors()
{
    glm::vec3 direction;

    direction.x =
        std::cos(glm::radians(yaw))
        * std::cos(glm::radians(pitch));

    direction.y =
        std::sin(glm::radians(pitch));

    direction.z =
        std::sin(glm::radians(yaw))
        * std::cos(glm::radians(pitch));

    front = glm::normalize(direction);

    glm::vec3 baseRight =
        glm::normalize(
            glm::cross(front, worldUp)
        );

    glm::vec3 baseUp =
        glm::normalize(
            glm::cross(baseRight, front)
        );

    float angle = glm::radians(roll);

    right =
        baseRight * std::cos(angle)
        - baseUp * std::sin(angle);

    up =
        baseRight * std::sin(angle)
        + baseUp * std::cos(angle);
}

glm::mat4 Camera::getViewMatrix() const
{
    return glm::lookAt(
        position,
        position + front,
        up
    );
}

glm::mat4 Camera::getProjectionMatrix(
    float aspectRatio
) const
{
    return glm::perspective(
        glm::radians(fieldOfView),
        aspectRatio,
        0.01f,
        100.0f
    );
}

glm::vec3 Camera::getPosition() const
{
    return position;
}