#pragma once
#include "Cue.hpp"
#include <vector>

class CueRack {
public:
    explicit CueRack(const glm::vec3& position);

    void build(MeshData& mesh) const;
    std::vector<Cue> createCues() const;

private:
    glm::vec3 position;
    static constexpr int count = 6;
    static constexpr float spacing = 0.105f;
};