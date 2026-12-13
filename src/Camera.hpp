#pragma once
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

class Camera {
public:
    Camera();

    void update(GLFWwindow* window,float dt);

    void setPosition(const glm::vec3& position);
    glm::vec3 getPosition() const;

    void setOrientation(
        float yaw,float pitch,float roll = 0.0f);

    void setInputEnabled(bool enabled);
    bool isInputEnabled() const;

    float getYaw() const;
    float getPitch() const;
    float getRoll() const;

    glm::vec3 getFront() const;
    glm::vec3 getRight() const;
    glm::vec3 getUp() const;

    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix(float aspect) const;

private:
    glm::vec3 position{0.0f,1.65f,3.0f};
    glm::vec3 front{0.0f,0.0f,-1.0f};
    glm::vec3 right{1.0f,0.0f,0.0f};
    glm::vec3 up{0.0f,1.0f,0.0f};
    glm::vec3 worldUp{0.0f,1.0f,0.0f};

    float yaw = -90.0f;
    float pitch = -15.0f;
    float roll = 0.0f;
    float sensitivity = 0.15f;
    float fov = 65.0f;

    double lastX = 0.0;
    double lastY = 0.0;

    bool firstMouse = true;
    bool inputEnabled = true;

    void processMouse(GLFWwindow* window);
    void processKeyboard(GLFWwindow* window,float dt);
    void updateVectors();
};