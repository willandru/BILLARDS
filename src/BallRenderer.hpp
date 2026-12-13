#pragma once
#include "Ball.hpp"
#include "Shader.hpp"
#include <glad/glad.h>
#include <vector>

class BallRenderer {
public:
    BallRenderer();
    ~BallRenderer();

    BallRenderer(const BallRenderer&) = delete;
    BallRenderer& operator=(const BallRenderer&) = delete;

    void draw(const std::vector<Ball>& balls,
        const glm::mat4& view,
        const glm::mat4& projection,
        const glm::vec3& cameraPosition);

private:
    struct Instance {
        glm::vec4 positionRadius;
        glm::vec4 colorNumber;
        glm::vec4 orientation;
        glm::vec4 properties;
    };

    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    GLuint instanceVbo = 0;

    GLsizei indexCount = 0;
    Shader shader;
    std::vector<Instance> instances;

    void buildSphere();
};