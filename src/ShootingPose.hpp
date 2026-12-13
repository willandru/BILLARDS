#pragma once
#include "Ball.hpp"
#include "Cue.hpp"
#include "Shooting.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

struct ShootingPose {
    bool valid = false;
    float elevation = 0.0f;
    float azimuth = 0.0f;
    glm::vec2 contact{0.0f};
    glm::vec3 direction{0.0f,0.0f,-1.0f};
    glm::vec3 contactPoint{0.0f};
    glm::vec3 contactOffset{0.0f};
    glm::vec3 tip{0.0f};
    glm::vec3 butt{0.0f};
    glm::vec3 bridge{0.0f};
    glm::vec3 grip{0.0f};
    glm::mat4 cueModel{1.0f};
    glm::mat4 rightModel{1.0f};
    glm::mat4 leftModel{1.0f};

    static glm::mat4 frame(
        const glm::vec3& position,
        const glm::vec3& axis,
        const glm::vec3& reference) {
        glm::vec3 y = glm::normalize(axis);
        glm::vec3 x = glm::normalize(
            glm::cross(y,reference));
        glm::vec3 z = glm::normalize(
            glm::cross(x,y));
        glm::mat4 model(1.0f);
        model[0] = glm::vec4(x,0.0f);
        model[1] = glm::vec4(y,0.0f);
        model[2] = glm::vec4(z,0.0f);
        model[3] = glm::vec4(position,1.0f);
        return model;
    }

    static glm::mat4 interpolate(
        const glm::mat4& a,
        const glm::mat4& b,float t) {
        glm::vec3 position = glm::mix(
            glm::vec3(a[3]),glm::vec3(b[3]),t);
        glm::quat qa = glm::quat_cast(glm::mat3(a));
        glm::quat qb = glm::quat_cast(glm::mat3(b));
        glm::mat4 result = glm::mat4_cast(
            glm::normalize(glm::slerp(qa,qb,t)));
        result[3] = glm::vec4(position,1.0f);
        return result;
    }

    static ShootingPose calculate(
        const Ball& ball,
        const glm::vec3& cameraPosition,
        const glm::vec3& tableOrigin,
        const TableConfig& tableConfig,
        float yawOffset = 0.0f,
        float requestedElevation = 5.0f,
        glm::vec2 contact = glm::vec2(0.0f)) {

        ShootingPose pose;
        const glm::vec3 up(0,1,0);
        constexpr float tipGap = 0.015f;
        constexpr float gripDistance = 0.22f;
        constexpr float maximumElevation = 35.0f;
        constexpr float maximumContact = 0.65f;

        glm::vec3 forward = ball.position-cameraPosition;
        forward.y = 0.0f;

        if (glm::length(forward)<0.001f)
            return pose;

        forward = glm::normalize(forward);

        glm::mat4 rotation = glm::rotate(
            glm::mat4(1.0f),
            glm::radians(yawOffset),up);

        forward = glm::normalize(
            glm::vec3(rotation*glm::vec4(forward,0.0f)));

        float contactLength = glm::length(contact);

        if (contactLength>maximumContact)
            contact *= maximumContact/contactLength;

        float clothHeight =
            tableOrigin.y+tableConfig.height;

        float railHeight = clothHeight+0.055f;
        float halfWidth = tableConfig.width*0.5f;
        float halfLength = tableConfig.length*0.5f;

        float initialElevation = std::clamp(
            requestedElevation,0.0f,maximumElevation);

        for (float elevation=initialElevation;
            elevation<=maximumElevation+0.001f;
            elevation+=0.5f) {

            float angle = glm::radians(elevation);

            glm::vec3 axis = glm::normalize(
                forward*std::cos(angle)-
                up*std::sin(angle));

            glm::vec3 lateral = glm::normalize(
                glm::cross(axis,up));

            glm::vec3 vertical = glm::normalize(
                glm::cross(lateral,axis));

            float x = contact.x*ball.radius;
            float y = contact.y*ball.radius;

            float depth = std::sqrt(std::max(
                ball.radius*ball.radius-x*x-y*y,
                0.0f));

            glm::vec3 offset =
                lateral*x+vertical*y-axis*depth;

            glm::vec3 contactPoint =
                ball.position+offset;

            glm::vec3 tip =
                contactPoint-axis*tipGap;

            bool clear = true;

            for (float s=0.0f;s<=Cue::length;s+=0.01f) {
                glm::vec3 p = tip-axis*s;
                glm::vec3 q = p-tableOrigin;

                float radius = glm::mix(
                    Cue::tipRadius,
                    Cue::buttRadius,
                    s/Cue::length);

                bool outside =
                    std::abs(q.x)>halfWidth ||
                    std::abs(q.z)>halfLength;

                bool overRail =
                    std::abs(q.x)<
                        halfWidth+tableConfig.railWidth &&
                    std::abs(q.z)<
                        halfLength+tableConfig.railWidth;

                if (p.y-radius<clothHeight &&
                    !outside) {
                    clear = false;
                    break;
                }

                if (outside && overRail &&
                    p.y-radius<railHeight) {
                    clear = false;
                    break;
                }
            }

            if (!clear)
                continue;

            glm::vec3 bridge(0.0f);
            bool bridgeValid = false;

            for (float distance=0.20f;
                distance>=0.06f;
                distance-=0.005f) {

                glm::vec3 candidate =
                    tip-axis*distance;

                glm::vec3 local =
                    candidate-tableOrigin;

                float height =
                    candidate.y-clothHeight;

                if (std::abs(local.x)<
                        halfWidth-0.045f &&
                    std::abs(local.z)<
                        halfLength-0.045f &&
                    height>=0.025f &&
                    height<=0.20f) {
                    bridge = candidate;
                    bridgeValid = true;
                    break;
                }
            }

            if (!bridgeValid)
                continue;

            pose.valid = true;
            pose.elevation = elevation;
            pose.azimuth = yawOffset;
            pose.contact = contact;
            pose.direction = axis;
            pose.contactOffset = offset;
            pose.contactPoint = contactPoint;
            pose.tip = tip;
            pose.butt = tip-axis*Cue::length;
            pose.grip = pose.butt+axis*gripDistance;
            pose.bridge = bridge;

            pose.cueModel = frame(
                pose.butt,axis,up);

            pose.rightModel = frame(
                pose.grip,axis,up);

            pose.rightModel = glm::translate(
                pose.rightModel,
                {0.0f,0.0f,-0.029f});

            pose.leftModel = frame(
                {bridge.x,clothHeight,bridge.z},
                forward,-up);

            float bridgeHeight =
                bridge.y-clothHeight;

            pose.leftModel = glm::scale(
                pose.leftModel,
                {1.0f,1.0f,bridgeHeight/0.055f});

            return pose;
        }

        return pose;
    }
};