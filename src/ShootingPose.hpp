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
    glm::vec3 direction{0.0f,0.0f,-1.0f};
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
        glm::vec3 x = glm::normalize(glm::cross(y,reference));
        glm::vec3 z = glm::normalize(glm::cross(x,y));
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
        const TableConfig& tableConfig) {
        ShootingPose pose;
        const glm::vec3 up(0,1,0);
        constexpr float tipGap = 0.015f;
        constexpr float gripDistance = 0.22f;
        glm::vec3 forward = ball.position-cameraPosition;
        forward.y = 0.0f;
        if (glm::length(forward)<0.001f)
            return pose;
        forward = glm::normalize(forward);
        float clothHeight = tableOrigin.y+tableConfig.height;
        float halfWidth = tableConfig.width*0.5f;
        float halfLength = tableConfig.length*0.5f;
        float bridgeDistance = 0.20f;
        glm::vec3 support = ball.position-forward*bridgeDistance;
        // Keep the bridge inside the playable surface.
        while (bridgeDistance>0.06f) {
            support = ball.position-forward*bridgeDistance;
            glm::vec3 local = support-tableOrigin;
            if (std::abs(local.x)<halfWidth-0.045f &&
                std::abs(local.z)<halfLength-0.045f)
                break;
            bridgeDistance -= 0.005f;
        }
        glm::vec3 local = support-tableOrigin;
        if (std::abs(local.x)>=halfWidth-0.045f ||
            std::abs(local.z)>=halfLength-0.045f)
            return pose;
        // Raise the butt enough to clear the rail.
        float angle = glm::radians(5.0f);
        float railHeight = clothHeight+0.055f;
        for (int i=0;i<50;++i) {
            glm::vec3 axis = glm::normalize(
                forward*std::cos(angle)-up*std::sin(angle));
            glm::vec3 tip = ball.position-axis*(ball.radius+tipGap);
            bool clear = true;
            for (float s=0.0f;s<Cue::length;s+=0.01f) {
                glm::vec3 p = tip-axis*s;
                glm::vec3 q = p-tableOrigin;
                bool outside =
                    std::abs(q.x)>halfWidth ||
                    std::abs(q.z)>halfLength;
                bool overRail =
                    std::abs(q.x)<halfWidth+tableConfig.railWidth &&
                    std::abs(q.z)<halfLength+tableConfig.railWidth;
                if (outside && overRail &&
                    p.y-Cue::buttRadius<railHeight) {
                    clear = false;
                    break;
                }
            }
            if (clear) {
                pose.valid = true;
                break;
            }
            angle += glm::radians(0.5f);
        }
        if (!pose.valid)
            return pose;
        pose.elevation = glm::degrees(angle);
        pose.direction = glm::normalize(
            forward*std::cos(angle)-up*std::sin(angle));
        pose.tip = ball.position-
            pose.direction*(ball.radius+tipGap);
        pose.butt = pose.tip-pose.direction*Cue::length;
        pose.grip = pose.butt+pose.direction*gripDistance;
        float bridgeAxisDistance =
            bridgeDistance/std::cos(angle)-
            (ball.radius+tipGap);
        pose.bridge = pose.tip-
            pose.direction*std::max(bridgeAxisDistance,0.0f);
        glm::vec3 lateral = glm::normalize(
            glm::cross(forward,up));
        pose.cueModel = frame(
            pose.butt,pose.direction,up);
        // The existing right-hand grip holds the cue at local Z=0.029.
        pose.rightModel = frame(
            pose.grip,pose.direction,up);
        pose.rightModel = glm::translate(
            pose.rightModel,{0.0f,0.0f,-0.029f});
        // Bridge mesh: local +Y points forward and +Z points down.
        pose.leftModel = frame(
            {pose.bridge.x,clothHeight,pose.bridge.z},
            forward,-up);
        // Match the bridge opening to the cue axis.
        float bridgeHeight = pose.bridge.y-clothHeight;
        pose.leftModel = glm::scale(
            pose.leftModel,
            {1.0f,1.0f,std::max(bridgeHeight/0.055f,0.5f)});
        return pose;
    }
};