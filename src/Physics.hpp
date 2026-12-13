#pragma once
#include "Ball.hpp"
#include "Table.hpp"
#include <glm/glm.hpp>
#include <vector>
#include <cstddef>

struct PhysicsConfig {
    float gravity = 9.81f;
    float ballRestitution = 0.95f;
    float cushionRestitution = 0.80f;
    float ballFriction = 0.06f;
    float cushionFriction = 0.14f;
    float slidingFriction = 0.20f;
    float rollingResistance = 0.015f;
    float spinDeceleration = 5.0f;
    float linearSleepThreshold = 0.001f;
    float angularSleepThreshold = 0.025f;
    int solverIterations = 6;
};

class Physics {
public:
    explicit Physics(
        std::vector<Ball>& balls,
        const PhysicsConfig& config = PhysicsConfig{});

    void addTable(
        const glm::vec3& origin,
        const TableConfig& config,
        std::size_t firstBall,
        std::size_t ballCount);

    void update(double dt);
    void reset();

    bool strike(
        int ballId,
        const glm::vec3& impulse,
        const glm::vec3& contactOffset = glm::vec3(0.0f));

    bool isMoving(int tableIndex) const;
    double getKineticEnergy(int tableIndex) const;

    static constexpr double fixedStep = 1.0/480.0;

private:
    struct Rail {
        glm::vec2 start;
        glm::vec2 end;
        glm::vec2 inward;
    };

    struct Pocket {
        glm::vec2 center;
        float radius;
    };

    struct Surface {
        glm::vec3 origin;
        TableConfig config;
        std::size_t firstBall;
        std::size_t ballCount;
        std::vector<Rail> rails;
        std::vector<Pocket> pockets;
    };

    struct BallState {
        bool falling = false;
        glm::vec2 pocketCenter{0.0f};
        float fallTime = 0.0f;
    };

    std::vector<Ball>& balls;
    std::vector<Ball> initialBalls;
    std::vector<BallState> states;
    std::vector<Surface> surfaces;

    PhysicsConfig config;
    double accumulator = 0.0;

    void step(float dt);
    void buildRails(Surface& surface);
    void buildPockets(Surface& surface);

    void applyClothFriction(Ball& ball,float dt);
    void integrateOrientation(Ball& ball,float dt);

    void resolveBallCollision(Ball& a,Ball& b);
    void resolveRailCollision(
        Ball& ball,const Surface& surface,const Rail& rail);

    bool detectPocket(
        std::size_t index,const Surface& surface);

    void updateFallingBall(
        std::size_t index,const Surface& surface,float dt);

    void enforceBounds(
        Ball& ball,const Surface& surface);

    void applyImpulse(
        Ball& ball,
        const glm::vec3& impulse,
        const glm::vec3& contactOffset);
};