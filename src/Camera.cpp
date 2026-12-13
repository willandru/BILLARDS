#include "Camera.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

Camera::Camera() {
    updateVectors();
}

void Camera::update(GLFWwindow* window, float dt) {
    processMouse(window);
    updateVectors();
    processKeyboard(window, dt);
    updateVectors();
}

void Camera::processMouse(GLFWwindow* window) {
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    if (firstMouse) {
        lastX = x;
        lastY = y;
        firstMouse = false;
    }

    yaw += static_cast<float>(x - lastX) * sensitivity;
    pitch += static_cast<float>(lastY - y) * sensitivity;
    pitch = std::clamp(pitch, -89.0f, 89.0f);
    lastX = x;
    lastY = y;
}

void Camera::processKeyboard(GLFWwindow* window, float dt) {
    bool crouch = glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS;
    bool sprint = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
    float speed = crouch ? 1.5f : (sprint ? 5.5f : 3.5f);

    glm::vec3 forward = glm::normalize(glm::vec3(front.x, 0.0f, front.z));
    glm::vec3 lateral = glm::normalize(glm::cross(forward, worldUp));
    glm::vec3 movement(0.0f);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) movement += forward;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) movement -= forward;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) movement += lateral;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) movement -= lateral;

    if (glm::dot(movement, movement) > 0.0f)
        position += glm::normalize(movement) * speed * dt;

    float targetHeight = crouch ? 0.95f : 1.65f;
    float targetRoll = 0.0f;
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) targetRoll = -12.0f;
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) targetRoll = 12.0f;

    float alpha = 1.0f - std::exp(-12.0f * dt);
    position.y += (targetHeight - position.y) * alpha;
    roll += (targetRoll - roll) * alpha;
}

void Camera::updateVectors() {
    float y = glm::radians(yaw);
    float p = glm::radians(pitch);
    float r = glm::radians(roll);

    front = glm::normalize(glm::vec3(
        std::cos(y) * std::cos(p),
        std::sin(p),
        std::sin(y) * std::cos(p)));

    glm::vec3 baseRight = glm::normalize(glm::cross(front, worldUp));
    glm::vec3 baseUp = glm::normalize(glm::cross(baseRight, front));
    right = baseRight * std::cos(r) + baseUp * std::sin(r);
    up = glm::normalize(glm::cross(right, front));
}

void Camera::setPosition(const glm::vec3& value) {
    position = value;
}

glm::vec3 Camera::getPosition() const {
    return position;
}

glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(position, position + front, up);
}

glm::mat4 Camera::getProjectionMatrix(float aspectRatio) const {
    return glm::perspective(glm::radians(fov),
        std::max(aspectRatio, 0.001f), 0.02f, 50.0f);
}