#include "Ball.hpp"
#include <array>
#include <cmath>

float Ball::getInertia() const {
    return 0.4f*mass*radius*radius;
}

namespace BallFactory {

static Ball create(int id,int number,float radius,float mass,
    const glm::vec3& color,const glm::vec3& position,bool striped) {
    Ball ball;
    ball.id = id;
    ball.number = number;
    ball.radius = radius;
    ball.mass = mass;
    ball.color = color;
    ball.position = position;
    ball.striped = striped;
    return ball;
}

std::vector<Ball> threeCushion(const glm::vec3& origin,float height) {
    constexpr float radius = 0.03075f;
    constexpr float mass = 0.210f;
    const float y = height+radius;

    return {
        create(0,0,radius,mass,{0.95f,0.95f,0.92f},
            origin+glm::vec3(-0.18f,y,0.71f),false),
        create(1,0,radius,mass,{0.95f,0.72f,0.025f},
            origin+glm::vec3(0.0f,y,0.71f),false),
        create(2,0,radius,mass,{0.78f,0.015f,0.025f},
            origin+glm::vec3(0.0f,y,-0.71f),false)
    };
}

std::vector<Ball> eightBall(const glm::vec3& origin,float height) {
    constexpr float radius = 0.028575f;
    constexpr float mass = 0.170f;
    constexpr float diameter = radius*2.0f;
    const float y = height+radius;
    const float spacing = diameter+0.0001f;
    const float rowSpacing = spacing*std::sqrt(3.0f)*0.5f;

    const std::array<glm::vec3,8> colors = {{
        {0.95f,0.72f,0.025f},
        {0.025f,0.10f,0.72f},
        {0.78f,0.015f,0.025f},
        {0.35f,0.035f,0.48f},
        {0.95f,0.28f,0.015f},
        {0.015f,0.42f,0.09f},
        {0.35f,0.015f,0.035f},
        {0.008f,0.008f,0.008f}
    }};

    const std::array<int,15> order = {
        1,
        10,2,
        3,8,11,
        12,4,13,5,
        6,14,7,9,15
    };

    std::vector<Ball> balls;
    balls.reserve(16);

    balls.push_back(create(3,0,radius,mass,
        {0.95f,0.95f,0.92f},
        origin+glm::vec3(0.0f,y,0.635f),false));

    int index = 0;
    for (int row=0;row<5;++row) {
        for (int col=0;col<=row;++col) {
            int number = order[index++];
            bool striped = number>8;
            int colorIndex = striped ? number-9 : number-1;

            float x = (col-row*0.5f)*spacing;
            float z = -0.635f-row*rowSpacing;

            balls.push_back(create(3+number,number,radius,mass,
                colors[colorIndex],
                origin+glm::vec3(x,y,z),striped));
        }
    }

    return balls;
}

}