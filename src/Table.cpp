#include "Table.hpp"
#include <glm/gtc/constants.hpp>
#include <vector>
#include <numeric>
#include <cmath>
#include <algorithm>
#include <stdexcept>

namespace {

float cross2D(const glm::vec2& a,const glm::vec2& b) {
    return a.x*b.y-a.y*b.x;
}

float polygonArea(const std::vector<glm::vec2>& polygon) {
    float area = 0.0f;
    for (std::size_t i=0;i<polygon.size();++i)
        area += cross2D(polygon[i],polygon[(i+1)%polygon.size()]);
    return area*0.5f;
}

bool insideTriangle(const glm::vec2& p,const glm::vec2& a,
    const glm::vec2& b,const glm::vec2& c) {
    constexpr float eps = 1e-8f;
    return cross2D(b-a,p-a)>=-eps &&
           cross2D(c-b,p-b)>=-eps &&
           cross2D(a-c,p-c)>=-eps;
}

// Ear clipping for simple concave polygons on the XZ plane.
void addSurface(MeshData& mesh,std::vector<glm::vec2> polygon,
    const glm::vec3& origin,float height,const Material& material) {
    if (polygon.size()<3) return;
    if (polygonArea(polygon)<0.0f)
        std::reverse(polygon.begin(),polygon.end());

    std::vector<std::size_t> ids(polygon.size());
    std::iota(ids.begin(),ids.end(),0);

    auto point = [&](std::size_t i) {
        return origin+glm::vec3(polygon[i].x,height,polygon[i].y);
    };

    while (ids.size()>3) {
        bool found = false;
        for (std::size_t i=0;i<ids.size();++i) {
            std::size_t prev = (i+ids.size()-1)%ids.size();
            std::size_t next = (i+1)%ids.size();
            std::size_t ia = ids[prev];
            std::size_t ib = ids[i];
            std::size_t ic = ids[next];

            const auto& a = polygon[ia];
            const auto& b = polygon[ib];
            const auto& c = polygon[ic];
            if (cross2D(b-a,c-b)<=1e-9f) continue;

            bool occupied = false;
            for (auto id : ids) {
                if (id==ia || id==ib || id==ic) continue;
                if (insideTriangle(polygon[id],a,b,c)) {
                    occupied = true;
                    break;
                }
            }
            if (occupied) continue;

            // Reversed XZ winding produces an upward normal.
            Geometry::addTriangle(mesh,point(ia),point(ic),
                point(ib),material);
            ids.erase(ids.begin()+i);
            found = true;
            break;
        }
        if (!found)
            throw std::runtime_error("Invalid table surface polygon");
    }

    Geometry::addTriangle(mesh,point(ids[0]),point(ids[2]),
        point(ids[1]),material);
}

}

TableConfig TableConfig::threeCushion() {
    return {GameMode::ThreeCushion,2.84f,1.42f,0.80f,
        0.17f,{0.025f,0.24f,0.48f}};
}

TableConfig TableConfig::eightBall() {
    return {GameMode::EightBall,2.54f,1.27f,0.80f,
        0.17f,{0.025f,0.27f,0.11f}};
}

Table::Table(const glm::vec3& position,const TableConfig& config)
    : position(position),config(config) {}

glm::vec2 Table::getCenter() const {
    return {position.x,position.z};
}

glm::vec2 Table::getOuterSize() const {
    return {config.width+2.0f*config.railWidth,
            config.length+2.0f*config.railWidth};
}

void Table::build(MeshData& mesh) const {
    const Material wood{{0.16f,0.065f,0.025f},0.38f,64.0f};
    const Material trim{{0.055f,0.025f,0.015f},0.30f,48.0f};
    const Material cloth{config.clothColor,0.015f,8.0f};
    const Material rubber{config.clothColor*0.85f,0.025f,12.0f};
    const Material pocket{{0.006f,0.006f,0.008f},0.01f,8.0f};
    const Material metal{{0.25f,0.26f,0.28f},0.75f,96.0f};
    const Material marker{{0.85f,0.80f,0.68f},0.20f,32.0f};

    const float W = config.width;
    const float L = config.length;
    const float H = config.height;
    const float R = config.railWidth;
    const float x = W*0.5f;
    const float z = L*0.5f;
    const float outerW = W+2.0f*R;
    const float outerL = L+2.0f*R;
    const bool pool = config.mode==GameMode::EightBall;
    const float corner = 0.075f;
    const float side = 0.065f;
    const float cushionWidth = 0.055f;
    const float cushionHeight = pool ? 0.037f : 0.040f;
    const float railTop = H+0.055f;
    const float railBottom = H-0.11f;
    const float railHeight = railTop-railBottom;
    const float railY = (railTop+railBottom)*0.5f;

    auto p = [&](float px,float py,float pz) {
        return position+glm::vec3(px,py,pz);
    };

    auto box = [&](glm::vec3 c,glm::vec3 s,float b,const Material& m) {
        Geometry::addBeveledBox(mesh,position+c,s,b,m);
    };

    auto solid = [&](glm::vec3 c,glm::vec3 s,const Material& m) {
        Geometry::addBox(mesh,position+c,s,m);
    };

    // Cabinet and structural support.
    box({0,H-0.205f,0},{outerW,0.19f,outerL},0.025f,wood);
    box({0,H-0.315f,0},{outerW-0.06f,0.04f,outerL-0.06f},0.012f,trim);
    solid({0,H-0.095f,0},{outerW-0.01f,0.03f,outerL-0.01f},trim);

    // Legs and adjustable feet.
    for (float sx : {-1.0f,1.0f}) {
        for (float sz : {-1.0f,1.0f}) {
            float lx = sx*(outerW*0.5f-0.25f);
            float lz = sz*(outerL*0.5f-0.34f);
            box({lx,0.255f,lz},{0.23f,0.45f,0.23f},0.025f,wood);
            box({lx,0.46f,lz},{0.28f,0.08f,0.28f},0.015f,trim);
            Geometry::addCylinder(mesh,p(lx,0.025f,lz),
                0.115f,0.05f,24,metal);
        }
    }

    // Playing surface.
    if (!pool) {
        solid({0,H-0.04f,0},{W,0.08f,L},cloth);
    } else {
        std::vector<glm::vec2> boundary;

        auto arc = [&](float cx,float cz,float radius,
            float begin,float end) {
            constexpr int segments = 16;
            for (int i=0;i<=segments;++i) {
                float a = glm::radians(begin+(end-begin)*i/segments);
                boundary.emplace_back(cx+radius*std::cos(a),
                    cz+radius*std::sin(a));
            }
        };

        // Continuous, non-self-intersecting pocket contour.
        arc(-x,-z,corner,0,90);
        arc(-x,0,side,-90,90);
        arc(-x,z,corner,-90,0);
        arc(x,z,corner,180,270);
        arc(x,0,side,90,270);
        arc(x,-z,corner,90,180);

        if (polygonArea(boundary)<0.0f)
            std::reverse(boundary.begin(),boundary.end());

        addSurface(mesh,boundary,position,H,cloth);

        // Slate edges and recessed pocket walls.
        for (std::size_t i=0;i<boundary.size();++i) {
            const auto& a = boundary[i];
            const auto& b = boundary[(i+1)%boundary.size()];
            Geometry::addQuad(mesh,
                p(a.x,H,a.y),p(b.x,H,b.y),
                p(b.x,H-0.075f,b.y),p(a.x,H-0.075f,a.y),
                pocket);
        }

        // Opaque pocket bottoms.
        for (float sx : {-1.0f,1.0f}) {
            for (float sz : {-1.0f,0.0f,1.0f}) {
                float radius = sz==0.0f ? side : corner;
                Geometry::addCylinder(mesh,
                    p(sx*x,H-0.076f,sz*z),
                    radius,0.004f,32,pocket);
            }
        }
    }

    // Long rails.
    for (float sx : {-1.0f,1.0f}) {
        float railX = sx*(x+(R+cushionWidth)*0.5f);

        auto longRail = [&](float a,float b) {
            solid({railX,railY,(a+b)*0.5f},
                {R-cushionWidth,railHeight,b-a},wood);

            solid({sx*(x+cushionWidth*0.5f),H-0.04f,(a+b)*0.5f},
                {cushionWidth,0.08f,b-a},cloth);

            Geometry::addCushion(mesh,p(sx*x,H,a),p(sx*x,H,b),
                {sx,0,0},cushionWidth,cushionHeight,rubber);
        };

        if (pool) {
            longRail(-z+corner,-side);
            longRail(side,z-corner);
        } else {
            longRail(-z,z);
        }
    }

    // Short rails.
    for (float sz : {-1.0f,1.0f}) {
        float gap = pool ? corner : 0.0f;
        float railZ = sz*(z+(R+cushionWidth)*0.5f);

        solid({0,railY,railZ},
            {W-2.0f*gap,railHeight,R-cushionWidth},wood);

        solid({0,H-0.04f,sz*(z+cushionWidth*0.5f)},
            {W-2.0f*gap,0.08f,cushionWidth},cloth);

        Geometry::addCushion(mesh,p(-x+gap,H,sz*z),
            p(x-gap,H,sz*z),{0,0,sz},
            cushionWidth,cushionHeight,rubber);
    }

    // Integrated corner and pocket finishing pieces.
    for (float sx : {-1.0f,1.0f}) {
        for (float sz : {-1.0f,1.0f}) {
            if (!pool) {
                solid({sx*(x+R*0.5f),railY,sz*(z+R*0.5f)},
                    {R,railHeight,R},wood);
            } else {
                float offset = (corner+R)*0.5f;
                float thickness = R-corner;

                solid({sx*(x+offset),railY,sz*(z+R*0.5f)},
                    {thickness,railHeight,R},trim);

                solid({sx*(x+corner*0.5f),railY,sz*(z+offset)},
                    {corner,railHeight,thickness},trim);
            }
        }

        if (pool) {
            solid({sx*(x+(R+side)*0.5f),railY,0},
                {R-side,railHeight,side*2.0f},trim);
        }
    }

    // Reference diamonds.
    for (float sx : {-1.0f,1.0f}) {
        for (int i=1;i<8;++i) {
            if (pool && i==4) continue;
            float mz = -z+L*i/8.0f;
            Geometry::addCylinder(mesh,
                p(sx*(x+(R+cushionWidth)*0.5f),railTop+0.001f,mz),
                0.007f,0.002f,4,marker);
        }
    }

    for (float sz : {-1.0f,1.0f}) {
        for (int i=1;i<4;++i) {
            float mx = -x+W*i/4.0f;
            Geometry::addCylinder(mesh,
                p(mx,railTop+0.001f,sz*(z+(R+cushionWidth)*0.5f)),
                0.007f,0.002f,4,marker);
        }
    }
}