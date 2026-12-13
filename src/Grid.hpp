#pragma once

#include <glad/glad.h>

class Grid
{
public:
    Grid(int halfSize, float spacing);
    ~Grid();

    Grid(const Grid&) = delete;
    Grid& operator=(const Grid&) = delete;

    void draw() const;

private:
    GLuint vao = 0;
    GLuint vbo = 0;

    GLsizei vertexCount = 0;
};