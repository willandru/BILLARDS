#include "Chalk.hpp"
#include <glm/gtc/constants.hpp>
#include <cmath>
#include <algorithm>

void Chalk::build(MeshData& mesh) {
    const Material paper{{0.68f,0.018f,0.025f},0.05f,8.0f};
    const Material blue{{0.025f,0.16f,0.58f},0.025f,6.0f};
    const Material label{{0.90f,0.82f,0.62f},0.04f,8.0f};

    constexpr float half = size*0.5f;
    constexpr float paperHeight = 0.019f;
    constexpr float radius = 0.0065f;
    constexpr float depth = 0.003f;
    constexpr int segments = 48;

    Geometry::addBox(mesh,{0,paperHeight*0.5f,0},
        {size,paperHeight,size},paper);

    Geometry::addBox(mesh,{0,0.010f,half+0.00005f},
        {0.015f,0.008f,0.0001f},label);

    for (int i=0;i<segments;++i) {
        float a = glm::two_pi<float>()*i/segments;
        float b = glm::two_pi<float>()*(i+1)/segments;

        glm::vec2 da(std::cos(a),std::sin(a));
        glm::vec2 db(std::cos(b),std::sin(b));

        glm::vec2 oa = da*half/
            std::max(std::abs(da.x),std::abs(da.y));
        glm::vec2 ob = db*half/
            std::max(std::abs(db.x),std::abs(db.y));

        glm::vec3 A(oa.x,size,oa.y);
        glm::vec3 B(ob.x,size,ob.y);
        glm::vec3 C(db.x*radius,size,db.y*radius);
        glm::vec3 D(da.x*radius,size,da.y*radius);

        Geometry::addQuad(mesh,A,D,C,B,blue);

        Geometry::addQuad(mesh,
            {oa.x,paperHeight,oa.y},A,B,
            {ob.x,paperHeight,ob.y},blue);

        Geometry::addTriangle(mesh,
            {0,size-depth,0},C,D,blue);
    }
}

std::vector<Chalk> Chalk::create(
    const glm::vec3& caromPosition,float caromHeight,
    const glm::vec3& poolPosition,float poolHeight) {

    return {
        {0,caromPosition+glm::vec3(-0.82f,caromHeight+0.055f,0.50f),false},
        {1,caromPosition+glm::vec3(0.82f,caromHeight+0.055f,-0.50f),false},
        {2,poolPosition+glm::vec3(0.745f,poolHeight+0.055f,0.55f),false}
    };
}

bool ChalkSurface::contains(
    const glm::vec3& point,float margin) const {

    return point.x>=minimum.x+margin &&
           point.x<=maximum.x-margin &&
           point.z>=minimum.y+margin &&
           point.z<=maximum.y-margin;
}

namespace ChalkPlacement {

std::vector<ChalkSurface> createSurfaces(
    const glm::vec3& origin,const TableConfig& config) {

    std::vector<ChalkSurface> surfaces;

    const float x = config.width*0.5f;
    const float z = config.length*0.5f;
    const float R = config.railWidth;
    const float height = origin.y+config.height+0.055f;

    constexpr float cushion = 0.055f;
    constexpr float corner = 0.075f;
    constexpr float side = 0.065f;

    const bool pool = config.mode==GameMode::EightBall;

    auto add = [&](float x1,float x2,float z1,float z2) {
        surfaces.push_back({
            {origin.x+std::min(x1,x2),
             origin.z+std::min(z1,z2)},
            {origin.x+std::max(x1,x2),
             origin.z+std::max(z1,z2)},
            height
        });
    };

    // Long rails.
    for (float sx : {-1.0f,1.0f}) {
        float inner = sx*(x+cushion);
        float outer = sx*(x+R);

        if (pool) {
            add(inner,outer,-z+corner,-side);
            add(inner,outer,side,z-corner);
        } else {
            add(inner,outer,-z,z);
        }
    }

    // Short rails.
    for (float sz : {-1.0f,1.0f}) {
        float inner = sz*(z+cushion);
        float outer = sz*(z+R);
        float gap = pool ? corner : 0.0f;

        add(-x+gap,x-gap,inner,outer);
    }

    // Solid corner surfaces of the carom table.
    if (!pool) {
        for (float sx : {-1.0f,1.0f}) {
            for (float sz : {-1.0f,1.0f}) {
                add(sx*x,sx*(x+R),sz*z,sz*(z+R));
            }
        }
    }

    return surfaces;
}

}