#include "Physics.hpp"
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
constexpr float epsilon = 1e-7f;
constexpr glm::vec3 up(0.0f,1.0f,0.0f);

glm::vec2 horizontal(const glm::vec3& v) {
    return {v.x,v.z};
}

glm::vec3 spatial(const glm::vec2& v) {
    return {v.x,0.0f,v.y};
}

float lengthSquared(const glm::vec3& v) {
    return glm::dot(v,v);
}

float lengthSquared(const glm::vec2& v) {
    return glm::dot(v,v);
}

float approachZero(float value,float amount) {
    if (value>0.0f)
        return std::max(0.0f,value-amount);
    return std::min(0.0f,value+amount);
}
}

Physics::Physics(
    std::vector<Ball>& balls,
    const PhysicsConfig& config)
    : balls(balls),
      initialBalls(balls),
      states(balls.size()),
      config(config) {}

void Physics::addTable(
    const glm::vec3& origin,
    const TableConfig& tableConfig,
    std::size_t firstBall,
    std::size_t ballCount) {

    if (firstBall>balls.size() ||
        ballCount>balls.size()-firstBall) {
        throw std::out_of_range("Invalid physics table ball range");
    }

    for (const Surface& existing : surfaces) {
        if (firstBall<existing.firstBall+existing.ballCount &&
            existing.firstBall<firstBall+ballCount) {
            throw std::runtime_error("Overlapping physics table ranges");
        }
    }

    Surface surface{
        origin,tableConfig,firstBall,ballCount,{},{}
    };

    buildRails(surface);
    buildPockets(surface);
    surfaces.push_back(surface);
}

void Physics::buildRails(Surface& surface) {
    const float x = surface.config.width*0.5f;
    const float z = surface.config.length*0.5f;
    const bool pool =
        surface.config.mode==GameMode::EightBall;

    constexpr float corner = 0.075f;
    constexpr float side = 0.065f;

    auto add = [&](glm::vec2 a,glm::vec2 b,
        glm::vec2 inward) {
        surface.rails.push_back({a,b,inward});
    };

    for (float sx : {-1.0f,1.0f}) {
        float railX = sx*x;
        glm::vec2 inward(-sx,0.0f);

        if (pool) {
            add({railX,-z+corner},
                {railX,-side},inward);

            add({railX,side},
                {railX,z-corner},inward);
        } else {
            add({railX,-z},
                {railX,z},inward);
        }
    }

    for (float sz : {-1.0f,1.0f}) {
        float railZ = sz*z;
        float gap = pool ? corner : 0.0f;

        add({-x+gap,railZ},
            {x-gap,railZ},
            {0.0f,-sz});
    }
}

void Physics::buildPockets(Surface& surface) {
    if (surface.config.mode!=GameMode::EightBall)
        return;

    float x = surface.config.width*0.5f;
    float z = surface.config.length*0.5f;

    for (float sx : {-1.0f,1.0f}) {
        surface.pockets.push_back({{sx*x,-z},0.075f});
        surface.pockets.push_back({{sx*x,0.0f},0.065f});
        surface.pockets.push_back({{sx*x,z},0.075f});
    }
}

void Physics::update(double dt) {
    accumulator += std::clamp(dt,0.0,0.10);

    while (accumulator>=fixedStep) {
        step(static_cast<float>(fixedStep));
        accumulator -= fixedStep;
    }
}

void Physics::reset() {
    balls = initialBalls;
    states.assign(balls.size(),BallState{});
    accumulator = 0.0;
}

void Physics::applyImpulse(
    Ball& ball,
    const glm::vec3& impulse,
    const glm::vec3& contactOffset) {

    ball.velocity += impulse/ball.mass;

    ball.angularVelocity +=
        glm::cross(contactOffset,impulse)/
        ball.getInertia();
}

bool Physics::strike(
    int ballId,
    const glm::vec3& impulse,
    const glm::vec3& contactOffset) {

    for (std::size_t i=0;i<balls.size();++i) {
        Ball& ball = balls[i];

        if (ball.id!=ballId)
            continue;

        if (!ball.active || states[i].falling)
            return false;

        glm::vec3 J(impulse.x,0.0f,impulse.z);
        glm::vec3 offset = contactOffset;

        float offsetLength = glm::length(offset);

        if (offsetLength>ball.radius)
            offset *= ball.radius/offsetLength;

        applyImpulse(ball,J,offset);
        ball.velocity.y = 0.0f;

        return true;
    }

    return false;
}

void Physics::applyClothFriction(
    Ball& ball,float dt) {

    const float R = ball.radius;
    const float m = ball.mass;
    const float I = ball.getInertia();

    glm::vec3 contactOffset = -R*up;

    glm::vec3 contactVelocity =
        ball.velocity+
        glm::cross(
            ball.angularVelocity,
            contactOffset);

    contactVelocity.y = 0.0f;

    float slipSpeed = glm::length(contactVelocity);

    if (slipSpeed>epsilon) {
        float effectiveInverseMass =
            1.0f/m+R*R/I;

        float requiredImpulse =
            slipSpeed/effectiveInverseMass;

        float maximumImpulse =
            config.slidingFriction*m*
            config.gravity*dt;

        float impulseMagnitude =
            std::min(requiredImpulse,maximumImpulse);

        glm::vec3 impulse =
            -contactVelocity/slipSpeed*
            impulseMagnitude;

        applyImpulse(ball,impulse,contactOffset);
    }

    contactVelocity =
        ball.velocity+
        glm::cross(
            ball.angularVelocity,
            contactOffset);

    contactVelocity.y = 0.0f;

    // Rolling without slipping.
    if (glm::length(contactVelocity)<0.00001f) {
        float speed = glm::length(ball.velocity);

        if (speed>epsilon) {
            float deceleration =
                config.rollingResistance*config.gravity;

            float newSpeed =
                std::max(0.0f,speed-deceleration*dt);

            ball.velocity *= newSpeed/speed;
        }

        float spin = ball.angularVelocity.y;

        ball.angularVelocity =
            glm::cross(up,ball.velocity)/R;

        ball.angularVelocity.y = spin;
    }

    // Dissipation of vertical-axis spin.
    ball.angularVelocity.y = approachZero(
        ball.angularVelocity.y,
        config.spinDeceleration*dt);

    ball.velocity.y = 0.0f;

    // Stop residual numerical motion.
    if (glm::length(ball.velocity)<
            config.linearSleepThreshold &&
        glm::length(ball.angularVelocity)<
            config.angularSleepThreshold) {

        ball.velocity = glm::vec3(0.0f);
        ball.angularVelocity = glm::vec3(0.0f);
    }
}

void Physics::integrateOrientation(
    Ball& ball,float dt) {

    float speed = glm::length(ball.angularVelocity);

    if (speed<epsilon)
        return;

    glm::vec3 axis =
        ball.angularVelocity/speed;

    glm::quat rotation =
        glm::angleAxis(speed*dt,axis);

    ball.orientation = glm::normalize(
        rotation*ball.orientation);
}

void Physics::resolveBallCollision(
    Ball& a,Ball& b) {

    glm::vec3 delta = b.position-a.position;
    delta.y = 0.0f;

    float distanceSquared = lengthSquared(delta);
    float minimumDistance = a.radius+b.radius;

    if (distanceSquared>
        minimumDistance*minimumDistance) {
        return;
    }

    float distance = std::sqrt(distanceSquared);

    glm::vec3 normal;

    if (distance>epsilon) {
        normal = delta/distance;
    } else {
        normal = glm::vec3(1.0f,0.0f,0.0f);
    }

    float invMassA = 1.0f/a.mass;
    float invMassB = 1.0f/b.mass;
    float invMassSum = invMassA+invMassB;

    glm::vec3 offsetA = normal*a.radius;
    glm::vec3 offsetB = -normal*b.radius;

    glm::vec3 contactA =
        a.velocity+
        glm::cross(a.angularVelocity,offsetA);

    glm::vec3 contactB =
        b.velocity+
        glm::cross(b.angularVelocity,offsetB);

    glm::vec3 relativeVelocity =
        contactB-contactA;

    float normalVelocity =
        glm::dot(relativeVelocity,normal);

    if (normalVelocity<0.0f) {
        float restitution =
            normalVelocity<-0.03f
            ? config.ballRestitution : 0.0f;

        float Jn =
            -(1.0f+restitution)*
            normalVelocity/invMassSum;

        glm::vec3 normalImpulse = Jn*normal;

        applyImpulse(a,-normalImpulse,offsetA);
        applyImpulse(b,normalImpulse,offsetB);

        // Horizontal tangential contact friction.
        glm::vec3 tangent =
            glm::normalize(glm::cross(up,normal));

        contactA =
            a.velocity+
            glm::cross(a.angularVelocity,offsetA);

        contactB =
            b.velocity+
            glm::cross(b.angularVelocity,offsetB);

        float tangentVelocity =
            glm::dot(contactB-contactA,tangent);

        float tangentInverseMass =
            invMassSum+
            a.radius*a.radius/a.getInertia()+
            b.radius*b.radius/b.getInertia();

        float Jt =
            -tangentVelocity/tangentInverseMass;

        float frictionLimit =
            config.ballFriction*Jn;

        Jt = std::clamp(
            Jt,-frictionLimit,frictionLimit);

        glm::vec3 tangentImpulse = Jt*tangent;

        applyImpulse(a,-tangentImpulse,offsetA);
        applyImpulse(b,tangentImpulse,offsetB);
    }

    // Mass-weighted penetration correction.
    float penetration = minimumDistance-distance;

    constexpr float slop = 0.00001f;
    constexpr float correctionFactor = 0.80f;

    float correctionMagnitude =
        std::max(penetration-slop,0.0f)*
        correctionFactor/invMassSum;

    glm::vec3 correction =
        correctionMagnitude*normal;

    a.position -= correction*invMassA;
    b.position += correction*invMassB;

    a.velocity.y = 0.0f;
    b.velocity.y = 0.0f;
}

void Physics::resolveRailCollision(
    Ball& ball,
    const Surface& surface,
    const Rail& rail) {

    glm::vec2 position =
        horizontal(ball.position-surface.origin);

    glm::vec2 segment = rail.end-rail.start;
    float segmentLengthSquared =
        lengthSquared(segment);

    if (segmentLengthSquared<epsilon)
        return;

    float t = glm::dot(
        position-rail.start,segment)/
        segmentLengthSquared;

    glm::vec2 normal2D;
    float penetration;

    if (t>=0.0f && t<=1.0f) {
        glm::vec2 closest =
            rail.start+t*segment;

        float signedDistance =
            glm::dot(
                position-closest,
                rail.inward);

        if (signedDistance>=ball.radius)
            return;

        normal2D = rail.inward;
        penetration = ball.radius-signedDistance;
    } else {
        // Rounded approximation of cushion endpoints.
        glm::vec2 closest =
            rail.start+
            std::clamp(t,0.0f,1.0f)*segment;

        glm::vec2 delta = position-closest;
        float distanceSquared = lengthSquared(delta);

        if (distanceSquared>=ball.radius*ball.radius)
            return;

        float distance = std::sqrt(distanceSquared);

        normal2D = distance>epsilon
            ? delta/distance
            : rail.inward;

        penetration = ball.radius-distance;
    }

    glm::vec3 normal = spatial(normal2D);

    ball.position += normal*penetration;

    glm::vec3 contactOffset =
        -ball.radius*normal;

    float normalVelocity =
        glm::dot(ball.velocity,normal);

    if (normalVelocity>=0.0f)
        return;

    float restitution =
        normalVelocity<-0.03f
        ? config.cushionRestitution : 0.0f;

    float Jn =
        -(1.0f+restitution)*
        normalVelocity*ball.mass;

    applyImpulse(
        ball,Jn*normal,contactOffset);

    glm::vec3 tangent =
        glm::normalize(glm::cross(up,normal));

    glm::vec3 contactVelocity =
        ball.velocity+
        glm::cross(
            ball.angularVelocity,
            contactOffset);

    float tangentVelocity =
        glm::dot(contactVelocity,tangent);

    float tangentInverseMass =
        1.0f/ball.mass+
        ball.radius*ball.radius/
        ball.getInertia();

    float Jt =
        -tangentVelocity/tangentInverseMass;

    float frictionLimit =
        config.cushionFriction*Jn;

    Jt = std::clamp(
        Jt,-frictionLimit,frictionLimit);

    applyImpulse(
        ball,Jt*tangent,contactOffset);

    ball.velocity.y = 0.0f;
}

bool Physics::detectPocket(
    std::size_t index,
    const Surface& surface) {

    Ball& ball = balls[index];
    BallState& state = states[index];

    if (!ball.active || state.falling)
        return false;

    glm::vec2 position =
        horizontal(ball.position-surface.origin);

    for (const Pocket& pocket : surface.pockets) {
        glm::vec2 delta =
            position-pocket.center;

        float captureRadius =
            pocket.radius-ball.radius*0.65f;

        if (lengthSquared(delta)>
            captureRadius*captureRadius) {
            continue;
        }

        state.falling = true;
        state.pocketCenter = pocket.center;
        state.fallTime = 0.0f;

        ball.velocity *= 0.35f;
        ball.velocity.y = 0.0f;

        return true;
    }

    return false;
}

void Physics::updateFallingBall(
    std::size_t index,
    const Surface& surface,float dt) {

    Ball& ball = balls[index];
    BallState& state = states[index];

    state.fallTime += dt;

    glm::vec2 target =
        horizontal(surface.origin)+
        state.pocketCenter;

    glm::vec2 current =
        horizontal(ball.position);

    float attraction =
        1.0f-std::exp(-18.0f*dt);

    current += (target-current)*attraction;

    ball.position.x = current.x;
    ball.position.z = current.y;

    ball.velocity.y -= config.gravity*dt;
    ball.position.y += ball.velocity.y*dt;

    integrateOrientation(ball,dt);

    float bottom =
        surface.origin.y+
        surface.config.height-0.074f+
        ball.radius;

    if (ball.position.y<=bottom) {
        ball.position.y = bottom;
        ball.velocity = glm::vec3(0.0f);
        ball.angularVelocity = glm::vec3(0.0f);

        // Remove the ball after entering the pocket.
        ball.active = false;
        state.falling = false;
    }
}

void Physics::enforceBounds(
    Ball& ball,
    const Surface& surface) {

    float x = surface.config.width*0.5f;
    float z = surface.config.length*0.5f;

    glm::vec2 position =
        horizontal(ball.position-surface.origin);

    bool pool =
        surface.config.mode==GameMode::EightBall;

    // Safety boundary for missed contacts.
    float limitX = pool
        ? x+ball.radius : x-ball.radius;

    float limitZ = pool
        ? z+ball.radius : z-ball.radius;

    if (position.x>limitX) {
        position.x = limitX;

        if (ball.velocity.x>0.0f)
            ball.velocity.x *=
                -config.cushionRestitution;
    }

    if (position.x<-limitX) {
        position.x = -limitX;

        if (ball.velocity.x<0.0f)
            ball.velocity.x *=
                -config.cushionRestitution;
    }

    if (position.y>limitZ) {
        position.y = limitZ;

        if (ball.velocity.z>0.0f)
            ball.velocity.z *=
                -config.cushionRestitution;
    }

    if (position.y<-limitZ) {
        position.y = -limitZ;

        if (ball.velocity.z<0.0f)
            ball.velocity.z *=
                -config.cushionRestitution;
    }

    ball.position.x =
        surface.origin.x+position.x;

    ball.position.z =
        surface.origin.z+position.y;
}

void Physics::step(float dt) {
    for (const Surface& surface : surfaces) {
        std::size_t first = surface.firstBall;
        std::size_t end = first+surface.ballCount;

        // Integrate motion and cloth friction.
        for (std::size_t i=first;i<end;++i) {
            Ball& ball = balls[i];

            if (!ball.active)
                continue;

            if (states[i].falling) {
                updateFallingBall(i,surface,dt);
                continue;
            }

            applyClothFriction(ball,dt);

            ball.position += ball.velocity*dt;

            ball.position.y =
                surface.origin.y+
                surface.config.height+
                ball.radius;

            integrateOrientation(ball,dt);

            detectPocket(i,surface);
        }

        // Iterative contact solver.
        for (int iteration=0;
            iteration<config.solverIterations;
            ++iteration) {

            for (std::size_t i=first;i<end;++i) {
                Ball& a = balls[i];

                if (!a.active || states[i].falling)
                    continue;

                for (std::size_t j=i+1;j<end;++j) {
                    Ball& b = balls[j];

                    if (!b.active || states[j].falling)
                        continue;

                    resolveBallCollision(a,b);
                }
            }

            for (std::size_t i=first;i<end;++i) {
                Ball& ball = balls[i];

                if (!ball.active || states[i].falling)
                    continue;

                if (detectPocket(i,surface))
                    continue;

                for (const Rail& rail : surface.rails)
                    resolveRailCollision(
                        ball,surface,rail);
            }
        }

        // Final containment and pocket detection.
        for (std::size_t i=first;i<end;++i) {
            Ball& ball = balls[i];

            if (!ball.active || states[i].falling)
                continue;

            if (detectPocket(i,surface))
                continue;

            enforceBounds(ball,surface);
        }
    }
}

bool Physics::isMoving(int tableIndex) const {
    if (tableIndex<0 ||
        tableIndex>=static_cast<int>(surfaces.size())) {
        return false;
    }

    const Surface& surface = surfaces[tableIndex];

    std::size_t end =
        surface.firstBall+surface.ballCount;

    for (std::size_t i=surface.firstBall;i<end;++i) {
        const Ball& ball = balls[i];

        if (!ball.active)
            continue;

        if (states[i].falling)
            return true;

        if (glm::length(ball.velocity)>
                config.linearSleepThreshold ||
            glm::length(ball.angularVelocity)>
                config.angularSleepThreshold) {
            return true;
        }
    }

    return false;
}

double Physics::getKineticEnergy(
    int tableIndex) const {

    if (tableIndex<0 ||
        tableIndex>=static_cast<int>(surfaces.size())) {
        return 0.0;
    }

    const Surface& surface = surfaces[tableIndex];

    std::size_t end =
        surface.firstBall+surface.ballCount;

    double energy = 0.0;

    for (std::size_t i=surface.firstBall;i<end;++i) {
        const Ball& ball = balls[i];

        if (!ball.active)
            continue;

        double translation =
            0.5*ball.mass*
            lengthSquared(ball.velocity);

        double rotation =
            0.5*ball.getInertia()*
            lengthSquared(ball.angularVelocity);

        energy += translation+rotation;
    }

    return energy;
}