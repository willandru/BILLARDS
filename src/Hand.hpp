#pragma once
#include "Geometry.hpp"

enum class HandPose {
    Relaxed,
    CueGrip,
    ChalkGrip
};

class Hand {
public:
    static void build(MeshData& mesh,bool right,HandPose pose);
};