#include "Camera.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

Camera::Camera() {
    updateVectors();
}

void Camera::update(GLFWwindow* window,float dt) {
    if (!inputEnabled)
        return;

    processMouse(window);
    updateVectors();

    processKeyboard(window,dt);
    updateVectors();
}

void Camera::setPosition(
    const glm::vec3& newPosition) {

    position = newPosition;
}

glm::vec3 Camera::getPosition() const {
    return position;
}

void Camera::setOrientation(
    float newYaw,float newPitch,float newRoll) {

    yaw = newYaw;
    pitch = std::clamp(newPitch,-89.0f,89.0f);
    roll = newRoll;

    updateVectors();
}

void Camera::setInputEnabled(bool enabled) {
    if (inputEnabled==enabled)
        return;

    inputEnabled = enabled;
    firstMouse = true;
}

bool Camera::isInputEnabled() const {
    return inputEnabled;
}

float Camera::getYaw() const {
    return yaw;
}

float Camera::getPitch() const {
    return pitch;
}

float Camera::getRoll() const {
    return roll;
}

glm::vec3 Camera::getFront() const {
    return front;
}

glm::vec3 Camera::getRight() const {
    return right;
}

glm::vec3 Camera::getUp() const {
    return up;
}

void Camera::processMouse(GLFWwindow* window) {
    double x,y;

    glfwGetCursorPos(window,&x,&y);

    if (firstMouse) {
        lastX = x;
        lastY = y;
        firstMouse = false;
        return;
    }

    float dx = static_cast<float>(x-lastX);
    float dy = static_cast<float>(lastY-y);

    lastX = x;
    lastY = y;

    yaw += dx*sensitivity;
    pitch += dy*sensitivity;

    pitch = std::clamp(pitch,-89.0f,89.0f);
}

void Camera::processKeyboard(
    GLFWwindow* window,float dt) {

    bool crouching =
        glfwGetKey(window,GLFW_KEY_LEFT_CONTROL)
            ==GLFW_PRESS;

    bool sprinting =
        glfwGetKey(window,GLFW_KEY_LEFT_SHIFT)
            ==GLFW_PRESS;

    float speed = crouching
        ? 1.5f : (sprinting ? 5.5f : 3.5f);

    glm::vec3 forward = glm::normalize(
        glm::vec3(front.x,0.0f,front.z));

    glm::vec3 lateral = glm::normalize(
        glm::cross(forward,worldUp));

    glm::vec3 movement(0.0f);

    if (glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS)
        movement += forward;

    if (glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS)
        movement -= forward;

    if (glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS)
        movement -= lateral;

    if (glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS)
        movement += lateral;

    if (glm::length(movement)>0.0001f)
        position += glm::normalize(movement)*speed*dt;

    float targetHeight =
        crouching ? 0.95f : 1.65f;

    float targetRoll = 0.0f;

    if (glfwGetKey(window,GLFW_KEY_Q)==GLFW_PRESS)
        targetRoll = -12.0f;

    if (glfwGetKey(window,GLFW_KEY_E)==GLFW_PRESS)
        targetRoll = 12.0f;

    float factor =
        1.0f-std::exp(-12.0f*dt);

    position.y +=
        (targetHeight-position.y)*factor;

    roll += (targetRoll-roll)*factor;
}

void Camera::updateVectors() {
    float yawRad = glm::radians(yaw);
    float pitchRad = glm::radians(pitch);
    float rollRad = glm::radians(roll);

    front = glm::normalize(glm::vec3(
        std::cos(yawRad)*std::cos(pitchRad),
        std::sin(pitchRad),
        std::sin(yawRad)*std::cos(pitchRad)));

    glm::vec3 baseRight = glm::normalize(
        glm::cross(front,worldUp));

    glm::vec3 baseUp = glm::normalize(
        glm::cross(baseRight,front));

    right = glm::normalize(
        baseRight*std::cos(rollRad)+
        baseUp*std::sin(rollRad));

    up = glm::normalize(
        glm::cross(right,front));
}

glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(
        position,position+front,up);
}

glm::mat4 Camera::getProjectionMatrix(
    float aspect) const {

    return glm::perspective(
        glm::radians(fov),
        std::max(aspect,0.001f),
        0.02f,
        50.0f);
}