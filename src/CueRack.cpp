#include "CueRack.hpp"

CueRack::CueRack(const glm::vec3& position)
    : position(position) {}

void CueRack::build(MeshData& mesh) const {
    const Material wood{{0.20f,0.075f,0.028f},0.35f,64.0f};
    const Material dark{{0.065f,0.028f,0.012f},0.20f,32.0f};
    const Material metal{{0.30f,0.31f,0.32f},0.65f,96.0f};

    Geometry::addBeveledBox(mesh,
        position+glm::vec3(0,0.025f,0.065f),
        {0.72f,0.05f,0.13f},0.008f,wood);

    Geometry::addBeveledBox(mesh,
        position+glm::vec3(0,1.20f,0.035f),
        {0.72f,0.09f,0.07f},0.008f,wood);

    for (float side : {-1.0f,1.0f}) {
        Geometry::addBeveledBox(mesh,
            position+glm::vec3(side*0.335f,0.61f,0.025f),
            {0.05f,1.22f,0.05f},0.006f,wood);

        for (float y : {0.12f,1.10f}) {
            Geometry::addBox(mesh,
                position+glm::vec3(side*0.335f,y,0.052f),
                {0.018f,0.018f,0.005f},metal);
        }
    }

    for (int i=0;i<count;++i) {
        float x = (i-(count-1)*0.5f)*spacing;

        Geometry::addCylinder(mesh,
            position+glm::vec3(x,0.051f,0.09f),
            0.023f,0.002f,24,dark);

        for (float side : {-1.0f,1.0f}) {
            Geometry::addBeveledBox(mesh,
                position+glm::vec3(x+side*0.018f,1.20f,0.09f),
                {0.014f,0.045f,0.055f},0.004f,dark);
        }
    }
}

std::vector<Cue> CueRack::createCues() const {
    std::vector<Cue> cues;
    cues.reserve(count);

    for (int i=0;i<count;++i) {
        Cue cue;
        cue.id = i;
        cue.homePosition = position+glm::vec3(
            (i-(count-1)*0.5f)*spacing,0.052f,0.09f);
        cues.push_back(cue);
    }

    return cues;
}