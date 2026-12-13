#pragma once
#include "Geometry.hpp"

enum class HandPose {
    Relaxed,
    CueGrip,
    ChalkGrip,
    Bridge
};

class Hand {
public:
    static void build(
        MeshData& mesh,bool right,HandPose pose);
};