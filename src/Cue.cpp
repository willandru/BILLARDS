#include "Cue.hpp"
#include <glm/gtc/constants.hpp>
#include <cmath>

namespace {

void taperedCylinder(MeshData& mesh,float bottom,float top,
    float r1,float r2,const Material& material) {
    constexpr int segments = 32;

    for (int i=0;i<segments;++i) {
        float a = glm::two_pi<float>()*i/segments;
        float b = glm::two_pi<float>()*(i+1)/segments;

        glm::vec3 p(r1*std::cos(a),bottom,r1*std::sin(a));
        glm::vec3 q(r1*std::cos(b),bottom,r1*std::sin(b));
        glm::vec3 r(r2*std::cos(b),top,r2*std::sin(b));
        glm::vec3 s(r2*std::cos(a),top,r2*std::sin(a));

        Geometry::addQuad(mesh,p,s,r,q,material);
        Geometry::addTriangle(mesh,{0,bottom,0},p,q,material);
        Geometry::addTriangle(mesh,{0,top,0},r,s,material);
    }
}

}

void Cue::build(MeshData& mesh) {
    const Material rubber{{0.012f,0.012f,0.012f},0.08f,16.0f};
    const Material darkWood{{0.19f,0.065f,0.025f},0.45f,80.0f};
    const Material grip{{0.025f,0.022f,0.018f},0.08f,12.0f};
    const Material maple{{0.76f,0.52f,0.27f},0.32f,64.0f};
    const Material ivory{{0.92f,0.90f,0.82f},0.35f,64.0f};
    const Material blue{{0.025f,0.15f,0.48f},0.04f,8.0f};
    const Material ring{{0.65f,0.48f,0.22f},0.65f,96.0f};

    taperedCylinder(mesh,0.000f,0.015f,0.014f,0.015f,rubber);
    taperedCylinder(mesh,0.015f,0.160f,0.015f,0.0145f,darkWood);
    taperedCylinder(mesh,0.160f,0.165f,0.0145f,0.0145f,ring);
    taperedCylinder(mesh,0.165f,0.440f,0.0145f,0.013f,grip);
    taperedCylinder(mesh,0.440f,0.445f,0.013f,0.013f,ring);
    taperedCylinder(mesh,0.445f,0.720f,0.013f,0.0105f,darkWood);
    taperedCylinder(mesh,0.720f,0.725f,0.0105f,0.0105f,ring);
    taperedCylinder(mesh,0.725f,1.420f,0.0105f,0.006f,maple);
    taperedCylinder(mesh,1.420f,1.445f,0.006f,0.006f,ivory);
    taperedCylinder(mesh,1.445f,1.450f,0.006f,0.0055f,blue);
}