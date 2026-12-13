#include "Grid.hpp"

#include <vector>
#include <glm/glm.hpp>

Grid::Grid(int halfSize, float spacing)
{
    std::vector<float> vertices;

    auto addVertex = [&vertices](
        const glm::vec3& position,
        const glm::vec3& color
    )
    {
        vertices.push_back(position.x);
        vertices.push_back(position.y);
        vertices.push_back(position.z);

        vertices.push_back(color.r);
        vertices.push_back(color.g);
        vertices.push_back(color.b);
    };

    auto addLine = [&](
        const glm::vec3& start,
        const glm::vec3& end,
        const glm::vec3& color
    )
    {
        addVertex(start, color);
        addVertex(end, color);
    };

    float extent =
        static_cast<float>(halfSize) * spacing;

    glm::vec3 gridColor(
        0.30f,
        0.32f,
        0.35f
    );

    for (int i = -halfSize; i <= halfSize; ++i)
    {
        if (i == 0)
            continue;

        float coordinate = i * spacing;

        // Lines parallel to Z
        addLine(
            {coordinate, 0.0f, -extent},
            {coordinate, 0.0f, extent},
            gridColor
        );

        // Lines parallel to X
        addLine(
            {-extent, 0.0f, coordinate},
            {extent, 0.0f, coordinate},
            gridColor
        );
    }

    // X axis: red
    addLine(
        {-extent, 0.0f, 0.0f},
        {extent, 0.0f, 0.0f},
        {1.0f, 0.15f, 0.15f}
    );

    // Y axis: green
    addLine(
        {0.0f, 0.0f, 0.0f},
        {0.0f, 3.0f, 0.0f},
        {0.15f, 1.0f, 0.15f}
    );

    // Z axis: blue
    addLine(
        {0.0f, 0.0f, -extent},
        {0.0f, 0.0f, extent},
        {0.15f, 0.35f, 1.0f}
    );

    vertexCount = static_cast<GLsizei>(
        vertices.size() / 6
    );

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(float),
        vertices.data(),
        GL_STATIC_DRAW
    );

    // Position attribute
    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        6 * sizeof(float),
        nullptr
    );

    glEnableVertexAttribArray(0);

    // Color attribute
    glVertexAttribPointer(
        1,
        3,
        GL_FLOAT,
        GL_FALSE,
        6 * sizeof(float),
        reinterpret_cast<void*>(
            3 * sizeof(float)
        )
    );

    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

Grid::~Grid()
{
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}

void Grid::draw() const
{
    glBindVertexArray(vao);

    glDrawArrays(
        GL_LINES,
        0,
        vertexCount
    );

    glBindVertexArray(0);
}