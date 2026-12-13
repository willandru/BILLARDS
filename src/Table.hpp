#pragma once
#include "Geometry.hpp"

enum class GameMode {
    ThreeCushion,
    EightBall
};

struct TableConfig {
    GameMode mode;
    float length;
    float width;
    float height;
    float railWidth;
    glm::vec3 clothColor;

    static TableConfig threeCushion();
    static TableConfig eightBall();
};

class Table {
public:
    Table(const glm::vec3& position, const TableConfig& config);
    void build(MeshData& mesh) const;
    glm::vec2 getCenter() const;
    glm::vec2 getOuterSize() const;

private:
    glm::vec3 position;
    TableConfig config;
};