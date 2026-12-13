#pragma once
#include "Ball.hpp"
#include "Table.hpp"
#include "Camera.hpp"
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <vector>

enum class ShootingState {
    Standing,
    Entering,
    Aiming,
    Exiting
};

struct ShootingConfig {
    float maximumDistance = 0.85f;
    float maximumBallDistance = 2.50f;
    float eyeHeightAboveCloth = 0.25f;
    float transitionSpeed = 9.0f;
    float positionTolerance = 0.001f;
    float angleTolerance = 0.10f;
};

class Shooting {
public:
    explicit Shooting(
        const ShootingConfig& config = ShootingConfig{});

    void addTable(
        const glm::vec3& origin,
        const TableConfig& config,
        int cueBallId);

    void update(
        GLFWwindow* window,
        Camera& camera,
        const std::vector<Ball>& balls,
        bool hasCue,
        float dt);

    bool isActive() const;
    bool isAiming() const;
    int getTableIndex() const;
    int getCueBallId() const;
    ShootingState getState() const;

private:
    struct Surface {
        glm::vec3 origin;
        TableConfig config;
        int cueBallId;
    };

    std::vector<Surface> surfaces;
    ShootingConfig config;
    ShootingState state = ShootingState::Standing;

    int selectedTable = -1;
    bool previousRightButton = false;

    glm::vec3 standingPosition{0.0f};
    glm::vec3 aimingPosition{0.0f};

    float standingYaw = 0.0f;
    float standingPitch = 0.0f;
    float standingRoll = 0.0f;

    float aimingYaw = 0.0f;
    float aimingPitch = 0.0f;

    int findNearestTable(
        const glm::vec3& position) const;

    const Ball* findCueBall(
        const std::vector<Ball>& balls,
        int id) const;

    bool enter(
        Camera& camera,
        const std::vector<Ball>& balls);

    void exit();
    void transition(Camera& camera,float dt);
};