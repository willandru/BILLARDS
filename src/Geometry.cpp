#include "Geometry.hpp"
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
#include <array>

namespace Geometry {

void addTriangle(MeshData& mesh, const glm::vec3& a,
    const glm::vec3& b, const glm::vec3& c, const Material& m) {
    glm::vec3 n = glm::cross(b-a,c-a);
    if (glm::dot(n,n)<1e-16f) return;
    n = glm::normalize(n);
    auto base = static_cast<std::uint32_t>(mesh.vertices.size());
    for (const auto& p : {a,b,c})
        mesh.vertices.push_back({p,n,m.color,m.specular,m.shininess});
    mesh.indices.insert(mesh.indices.end(),{base,base+1,base+2});
}

void addQuad(MeshData& mesh, const glm::vec3& a,
    const glm::vec3& b, const glm::vec3& c,
    const glm::vec3& d, const Material& m) {
    glm::vec3 n = glm::cross(b-a,c-a);
    if (glm::dot(n,n)<1e-16f) return;
    n = glm::normalize(n);
    auto base = static_cast<std::uint32_t>(mesh.vertices.size());
    for (const auto& p : {a,b,c,d})
        mesh.vertices.push_back({p,n,m.color,m.specular,m.shininess});
    mesh.indices.insert(mesh.indices.end(),
        {base,base+1,base+2,base,base+2,base+3});
}

// Orient convex geometry faces away from an interior point.
static void outwardTriangle(MeshData& mesh, const glm::vec3& a,
    const glm::vec3& b, const glm::vec3& c,
    const glm::vec3& interior, const Material& m) {
    glm::vec3 n = glm::cross(b-a,c-a);
    glm::vec3 midpoint = (a+b+c)/3.0f;
    if (glm::dot(n,midpoint-interior)<0.0f)
        addTriangle(mesh,a,c,b,m);
    else
        addTriangle(mesh,a,b,c,m);
}

static void outwardQuad(MeshData& mesh, const glm::vec3& a,
    const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
    const glm::vec3& interior, const Material& m) {
    glm::vec3 n = glm::cross(b-a,c-a);
    glm::vec3 midpoint = (a+b+c+d)*0.25f;
    if (glm::dot(n,midpoint-interior)<0.0f)
        addQuad(mesh,d,c,b,a,m);
    else
        addQuad(mesh,a,b,c,d,m);
}

void addBox(MeshData& mesh, const glm::vec3& center,
    const glm::vec3& size, const Material& m) {
    glm::vec3 h = size*0.5f;
    glm::vec3 p[] = {
        center+glm::vec3(-h.x,-h.y,-h.z),
        center+glm::vec3( h.x,-h.y,-h.z),
        center+glm::vec3( h.x, h.y,-h.z),
        center+glm::vec3(-h.x, h.y,-h.z),
        center+glm::vec3(-h.x,-h.y, h.z),
        center+glm::vec3( h.x,-h.y, h.z),
        center+glm::vec3( h.x, h.y, h.z),
        center+glm::vec3(-h.x, h.y, h.z)
    };
    addQuad(mesh,p[4],p[5],p[6],p[7],m);
    addQuad(mesh,p[1],p[0],p[3],p[2],m);
    addQuad(mesh,p[0],p[4],p[7],p[3],m);
    addQuad(mesh,p[5],p[1],p[2],p[6],m);
    addQuad(mesh,p[3],p[7],p[6],p[2],m);
    addQuad(mesh,p[0],p[1],p[5],p[4],m);
}

void addBeveledBox(MeshData& mesh, const glm::vec3& center,
    const glm::vec3& size, float bevel, const Material& m) {
    glm::vec3 h = size*0.5f;
    float b = std::clamp(bevel,0.0f,
        std::min({h.x,h.y,h.z})*0.45f);
    if (b<=0.000001f) {
        addBox(mesh,center,size,m);
        return;
    }

    using Ring = std::array<glm::vec3,8>;
    auto ring = [&](float y,float inset)->Ring {
        float x = h.x-inset;
        float z = h.z-inset;
        float c = b;
        return {
            center+glm::vec3(-x+c,y,-z),
            center+glm::vec3(-x,y,-z+c),
            center+glm::vec3(-x,y,z-c),
            center+glm::vec3(-x+c,y,z),
            center+glm::vec3(x-c,y,z),
            center+glm::vec3(x,y,z-c),
            center+glm::vec3(x,y,-z+c),
            center+glm::vec3(x-c,y,-z)
        };
    };

    Ring rings[] = {
        ring(-h.y,b),
        ring(-h.y+b,0.0f),
        ring(h.y-b,0.0f),
        ring(h.y,b)
    };

    for (int k=0;k<3;++k) {
        for (int i=0;i<8;++i) {
            int j = (i+1)%8;
            outwardQuad(mesh,rings[k][i],rings[k][j],
                rings[k+1][j],rings[k+1][i],center,m);
        }
    }

    glm::vec3 top = center+glm::vec3(0,h.y,0);
    glm::vec3 bottom = center-glm::vec3(0,h.y,0);
    for (int i=0;i<8;++i) {
        int j = (i+1)%8;
        outwardTriangle(mesh,top,rings[3][i],rings[3][j],center,m);
        outwardTriangle(mesh,bottom,rings[0][i],rings[0][j],center,m);
    }
}

void addCylinder(MeshData& mesh, const glm::vec3& center,
    float radius,float height,int segments,const Material& m) {
    segments = std::max(segments,3);
    float h = height*0.5f;
    glm::vec3 top = center+glm::vec3(0,h,0);
    glm::vec3 bottom = center-glm::vec3(0,h,0);

    for (int i=0;i<segments;++i) {
        float a = glm::two_pi<float>()*i/segments;
        float b = glm::two_pi<float>()*(i+1)/segments;
        glm::vec3 p(radius*std::cos(a),0,radius*std::sin(a));
        glm::vec3 q(radius*std::cos(b),0,radius*std::sin(b));
        outwardQuad(mesh,bottom+p,top+p,top+q,bottom+q,center,m);
        outwardTriangle(mesh,top,top+q,top+p,center,m);
        outwardTriangle(mesh,bottom,bottom+p,bottom+q,center,m);
    }
}

void addCushion(MeshData& mesh,const glm::vec3& start,
    const glm::vec3& end,const glm::vec3& outward,
    float width,float height,const Material& m) {
    glm::vec3 n = glm::normalize(outward);
    glm::vec3 y(0,1,0);

    glm::vec3 profile[] = {
        n*(width*0.35f),
        y*(height*0.65f),
        n*(width*0.45f)+y*height,
        n*width+y*height,
        n*width
    };

    glm::vec3 center = (start+end)*0.5f
        +n*(width*0.55f)+y*(height*0.5f);

    for (int i=0;i<5;++i) {
        int j = (i+1)%5;
        outwardQuad(mesh,start+profile[i],end+profile[i],
            end+profile[j],start+profile[j],center,m);
    }

    for (int i=1;i<4;++i) {
        outwardTriangle(mesh,start+profile[0],start+profile[i],
            start+profile[i+1],center,m);
        outwardTriangle(mesh,end+profile[0],end+profile[i],
            end+profile[i+1],center,m);
    }
}

}