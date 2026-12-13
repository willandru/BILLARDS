#pragma once
#include "Geometry.hpp"

class Room {
public:
    Room(float width, float length, float height);
    void build(MeshData& mesh) const;

private:
    float width, length, height;
};