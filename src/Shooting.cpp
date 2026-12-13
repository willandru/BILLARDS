#include "Shooting.hpp"
#include <algorithm>
#include <cmath>

namespace {
float angleDifference(float target,float current) {
    return std::remainder(target-current,360.0f);
}

float interpolateAngle(
    float current,float target,float factor) {
    return current+
        angleDifference(target,current)*factor;
}
}

Shooting::Shooting(const ShootingConfig& config)
    : config(config) {}

void Shooting::addTable(
    const glm::vec3& origin,
    const TableConfig& tableConfig,
    int cueBallId) {

    surfaces.push_back({
        origin,tableConfig,cueBallId
    });
}

bool Shooting::isActive() const {
    return state!=ShootingState::Standing;
}

bool Shooting::isAiming() const {
    return state==ShootingState::Aiming;
}

int Shooting::getTableIndex() const {
    return selectedTable;
}

ShootingState Shooting::getState() const {
    return state;
}

int Shooting::getCueBallId() const {
    if (selectedTable<0)
        return -1;

    return surfaces[selectedTable].cueBallId;
}

int Shooting::findNearestTable(
    const glm::vec3& position) const {

    int nearest = -1;
    float minimumDistance = config.maximumDistance;

    for (int i=0;i<static_cast<int>(surfaces.size());++i) {
        const Surface& surface = surfaces[i];

        glm::vec2 center(
            surface.origin.x,
            surface.origin.z);

        glm::vec2 halfSize(
            surface.config.width*0.5f+
                surface.config.railWidth,
            surface.config.length*0.5f+
                surface.config.railWidth);

        glm::vec2 player(position.x,position.z);

        glm::vec2 closest = glm::clamp(
            player,
            center-halfSize,
            center+halfSize);

        float distance = glm::length(player-closest);

        if (distance<=minimumDistance) {
            minimumDistance = distance;
            nearest = i;
        }
    }

    return nearest;
}

const Ball* Shooting::findCueBall(
    const std::vector<Ball>& balls,
    int id) const {

    for (const Ball& ball : balls) {
        if (ball.id==id && ball.active)
            return &ball;
    }

    return nullptr;
}

bool Shooting::enter(
    Camera& camera,
    const std::vector<Ball>& balls) {

    int tableIndex =
        findNearestTable(camera.getPosition());

    if (tableIndex<0)
        return false;

    const Surface& surface = surfaces[tableIndex];

    const Ball* cueBall =
        findCueBall(balls,surface.cueBallId);

    if (!cueBall)
        return false;

    if (glm::length(cueBall->velocity)>0.001f ||
        glm::length(cueBall->angularVelocity)>0.025f)
        return false;

    glm::vec3 position = camera.getPosition();

    glm::vec2 horizontalDelta(
        cueBall->position.x-position.x,
        cueBall->position.z-position.z);

    float distance = glm::length(horizontalDelta);

    if (distance>config.maximumBallDistance ||
        distance<0.001f)
        return false;

    standingPosition = position;
    standingYaw = camera.getYaw();
    standingPitch = camera.getPitch();
    standingRoll = camera.getRoll();

    aimingPosition = standingPosition;

    aimingPosition.y =
        surface.origin.y+
        surface.config.height+
        config.eyeHeightAboveCloth;

    glm::vec3 direction = glm::normalize(
        cueBall->position-aimingPosition);

    aimingYaw = glm::degrees(
        std::atan2(direction.z,direction.x));

    aimingPitch = glm::degrees(
        std::asin(
            std::clamp(direction.y,-1.0f,1.0f)));

    selectedTable = tableIndex;
    state = ShootingState::Entering;

    camera.setInputEnabled(false);

    return true;
}

void Shooting::exit() {
    if (state==ShootingState::Standing)
        return;

    state = ShootingState::Exiting;
}

void Shooting::transition(
    Camera& camera,float dt) {

    bool entering =
        state==ShootingState::Entering;

    glm::vec3 targetPosition =
        entering ? aimingPosition : standingPosition;

    float targetYaw =
        entering ? aimingYaw : standingYaw;

    float targetPitch =
        entering ? aimingPitch : standingPitch;

    float targetRoll =
        entering ? 0.0f : standingRoll;

    float factor =
        1.0f-std::exp(-config.transitionSpeed*dt);

    glm::vec3 position = glm::mix(
        camera.getPosition(),
        targetPosition,
        factor);

    float yaw = interpolateAngle(
        camera.getYaw(),targetYaw,factor);

    float pitch = interpolateAngle(
        camera.getPitch(),targetPitch,factor);

    float roll = interpolateAngle(
        camera.getRoll(),targetRoll,factor);

    camera.setPosition(position);
    camera.setOrientation(yaw,pitch,roll);

    bool positionReady =
        glm::length(position-targetPosition)<
        config.positionTolerance;

    bool orientationReady =
        std::abs(angleDifference(targetYaw,yaw))<
            config.angleTolerance &&
        std::abs(angleDifference(targetPitch,pitch))<
            config.angleTolerance &&
        std::abs(angleDifference(targetRoll,roll))<
            config.angleTolerance;

    if (!positionReady || !orientationReady)
        return;

    camera.setPosition(targetPosition);

    camera.setOrientation(
        targetYaw,targetPitch,targetRoll);

    if (entering) {
        state = ShootingState::Aiming;
    } else {
        state = ShootingState::Standing;
        selectedTable = -1;
        camera.setInputEnabled(true);
    }
}

void Shooting::update(
    GLFWwindow* window,
    Camera& camera,
    const std::vector<Ball>& balls,
    bool hasCue,
    float dt) {

    bool rightButton =
        glfwGetMouseButton(
            window,GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS;

    bool pressed =
        rightButton && !previousRightButton;

    previousRightButton = rightButton;

    if (pressed) {
        if (state==ShootingState::Standing && hasCue) {
            enter(camera,balls);
        } else if (
            state==ShootingState::Entering ||
            state==ShootingState::Aiming) {
            exit();
        }
    }

    if (isActive() &&
        state!=ShootingState::Exiting) {

        const Ball* cueBall =
            findCueBall(balls,getCueBallId());

        if (!hasCue || !cueBall ||
            glm::length(cueBall->velocity)>0.001f ||
            glm::length(cueBall->angularVelocity)>0.025f) {
            exit();
        }
    }

    if (state==ShootingState::Entering ||
        state==ShootingState::Exiting) {
        transition(camera,dt);
    }
}