#include "Room.hpp"

Room::Room(float width,float length,float height)
    : width(width),length(length),height(height) {}

void Room::build(MeshData& mesh) const {
    const Material floor{{0.18f,0.13f,0.085f},0.12f,32.0f};
    const Material wall{{0.24f,0.26f,0.28f},0.02f,8.0f};
    const Material ceiling{{0.35f,0.35f,0.33f},0.02f,8.0f};
    const Material trim{{0.065f,0.045f,0.03f},0.12f,24.0f};
    const Material lamp{{0.035f,0.035f,0.04f},0.35f,48.0f};
    const Material diffuser{{1.0f,0.96f,0.85f},0.0f,1.0f};

    auto box = [&](glm::vec3 c,glm::vec3 s,const Material& m) {
        Geometry::addBox(mesh,c,s,m);
    };

    box({0,-0.05f,0},{width,0.10f,length},floor);
    box({0,height+0.05f,0},{width,0.10f,length},ceiling);

    for (float sx : {-1.0f,1.0f}) {
        box({sx*(width*0.5f+0.05f),height*0.5f,0},
            {0.10f,height,length+0.20f},wall);
        box({sx*(width*0.5f-0.015f),0.06f,0},
            {0.03f,0.12f,length},trim);
    }

    for (float sz : {-1.0f,1.0f}) {
        box({0,height*0.5f,sz*(length*0.5f+0.05f)},
            {width,height,0.10f},wall);
        box({0,0.06f,sz*(length*0.5f-0.015f)},
            {width,0.12f,0.03f},trim);
    }

    // Suspended luminaires above both tables.
    for (float x : {-2.5f,2.5f}) {
        for (float z : {-0.65f,0.65f}) {
            box({x,(height+2.45f)*0.5f,z},
                {0.025f,height-2.45f,0.025f},lamp);
        }

        Geometry::addBeveledBox(mesh,{x,2.45f,0},
            {0.75f,0.13f,2.0f},0.025f,lamp);

        box({x,2.379f,0},{0.65f,0.012f,1.90f},diffuser);
    }
}