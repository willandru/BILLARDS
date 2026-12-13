#pragma once
#include "ShootingPose.hpp"
#include "Physics.hpp"
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

struct StrokeConfig {
    float sensitivity = 0.00075f;
    float maximumRetraction = 0.25f;
    float maximumVelocity = 6.0f;
    float minimumVelocity = 0.05f;
    float restitution = 0.75f;
    float returnSpeed = 15.0f;
    float initialGap = 0.015f;
};

class StrokeController {
public:
    explicit StrokeController(
        const StrokeConfig& config = StrokeConfig{})
        : config(config) {}

    void reset() {
        active = false;
        impacted = false;
        displacement = 0.0f;
        velocity = 0.0f;
        lastImpulse = 0.0f;
        lastImpactVelocity = 0.0f;
    }

    bool isActive() const {
        return active;
    }

    bool hasImpacted() const {
        return impacted;
    }

    float getDisplacement() const {
        return displacement;
    }

    float getVelocity() const {
        return velocity;
    }

    float getLastImpulse() const {
        return lastImpulse;
    }

    float getLastImpactVelocity() const {
        return lastImpactVelocity;
    }

    bool update(GLFWwindow* window,
        const ShootingPose& pose,
        const Ball& ball,
        Physics& physics,
        int tableIndex,float dt) {

        bool pressed = glfwGetMouseButton(
            window,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;

        if (!pose.valid || impacted)
            return false;

        if (!pressed) {
            active = false;
            velocity = 0.0f;
            displacement *= std::exp(
                -config.returnSpeed*dt);
            if (std::abs(displacement)<0.0001f)
                displacement = 0.0f;
            return false;
        }

        double x,y;
        glfwGetCursorPos(window,&x,&y);

        if (!active) {
            active = true;
            lastY = y;
            velocity = 0.0f;
            return false;
        }

        float mouseDelta =
            static_cast<float>(lastY-y);
        lastY = y;

        if (dt<=0.000001f)
            return false;

        float requestedMovement =
            mouseDelta*config.sensitivity;

        float movement = std::clamp(
            requestedMovement,
            -config.maximumVelocity*dt,
             config.maximumVelocity*dt);

        float previous = displacement;
        float proposed = previous+movement;

        proposed = std::max(
            proposed,-config.maximumRetraction);

        velocity = (proposed-previous)/dt;

        float contactDistance = glm::dot(
            pose.contactPoint-pose.tip,
            pose.direction);

        contactDistance = std::max(
            contactDistance,0.0f);

        // No contact during backward movement.
        if (proposed<contactDistance ||
            velocity<=0.0f) {
            displacement = proposed;
            return false;
        }

        // The tip has reached the ball surface.
        displacement = contactDistance;

        if (velocity<config.minimumVelocity)
            return false;

        if (physics.isMoving(tableIndex))
            return false;

        // The current physics engine constrains
        // translational motion to the table plane.
        glm::vec3 direction(
            pose.direction.x,0.0f,pose.direction.z);

        float horizontalLength =
            glm::length(direction);

        if (horizontalLength<0.0001f)
            return false;

        direction /= horizontalLength;

        float impactSpeed =
            velocity*horizontalLength;

        glm::vec3 lever = glm::cross(
            pose.contactOffset,direction);

        float inverseEffectiveMass =
            1.0f/Cue::mass+
            1.0f/ball.mass+
            glm::dot(lever,lever)/ball.getInertia();

        float impulse =
            (1.0f+config.restitution)*
            impactSpeed/inverseEffectiveMass;

        if (!physics.strike(
            ball.id,
            direction*impulse,
            pose.contactOffset)) {
            return false;
        }

        lastImpulse = impulse;
        lastImpactVelocity = velocity;
        impacted = true;
        active = false;
        return true;
    }

    ShootingPose apply(
        const ShootingPose& base) const {

        ShootingPose result = base;

        if (!base.valid)
            return result;

        glm::vec3 translation =
            base.direction*displacement;

        result.tip += translation;
        result.butt += translation;
        result.grip += translation;

        glm::mat4 transform = glm::translate(
            glm::mat4(1.0f),translation);

        result.cueModel =
            transform*base.cueModel;

        result.rightModel =
            transform*base.rightModel;

        // The bridge remains fixed.
        return result;
    }

private:
    StrokeConfig config;
    bool active = false;
    bool impacted = false;
    float displacement = 0.0f;
    float velocity = 0.0f;
    float lastImpulse = 0.0f;
    float lastImpactVelocity = 0.0f;
    double lastY = 0.0;
};