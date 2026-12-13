#include "Hand.hpp"
#include <glm/gtc/constants.hpp>
#include <cmath>
#include <vector>
#include <algorithm>

namespace {
void ellipsoid(MeshData& mesh,const glm::vec3& center,
    const glm::vec3& radii,const glm::mat3& rotation,
    const Material& material,bool mirror) {
    constexpr int stacks = 12;
    constexpr int slices = 20;
    std::uint32_t base =
        static_cast<std::uint32_t>(mesh.vertices.size());
    for (int i=0;i<=stacks;++i) {
        float theta = glm::pi<float>()*i/stacks;
        for (int j=0;j<=slices;++j) {
            float phi = glm::two_pi<float>()*j/slices;
            glm::vec3 unit(
                std::sin(theta)*std::cos(phi),
                std::cos(theta),
                std::sin(theta)*std::sin(phi));
            glm::vec3 p = center+rotation*(unit*radii);
            glm::vec3 n = glm::normalize(rotation*(unit/radii));
            if (mirror) {
                p.x = -p.x;
                n.x = -n.x;
            }
            mesh.vertices.push_back({
                p,n,material.color,
                material.specular,material.shininess
            });
        }
    }
    auto triangle = [&](std::uint32_t a,std::uint32_t b,
        std::uint32_t c) {
        const auto& A = mesh.vertices[a];
        const auto& B = mesh.vertices[b];
        const auto& C = mesh.vertices[c];
        glm::vec3 n = glm::cross(
            B.position-A.position,C.position-A.position);
        if (glm::dot(n,A.normal+B.normal+C.normal)<0.0f)
            std::swap(b,c);
        mesh.indices.insert(mesh.indices.end(),{a,b,c});
    };
    for (int i=0;i<stacks;++i) {
        for (int j=0;j<slices;++j) {
            std::uint32_t a = base+i*(slices+1)+j;
            std::uint32_t b = a+slices+1;
            if (i!=0)
                triangle(a,a+1,b);
            if (i!=stacks-1)
                triangle(a+1,b+1,b);
        }
    }
}

void segment(MeshData& mesh,const glm::vec3& a,
    const glm::vec3& b,float rx,float rz,
    const Material& material,bool mirror) {
    glm::vec3 delta = b-a;
    float length = glm::length(delta);
    if (length<0.0001f) return;
    glm::vec3 y = delta/length;
    glm::vec3 reference = std::abs(y.z)<0.95f
        ? glm::vec3(0,0,1) : glm::vec3(1,0,0);
    glm::vec3 x = glm::normalize(glm::cross(y,reference));
    glm::vec3 z = glm::normalize(glm::cross(x,y));
    ellipsoid(mesh,(a+b)*0.5f,
        {rx,length*0.5f+std::min(rx,rz)*0.55f,rz},
        glm::mat3(x,y,z),material,mirror);
}

void buildBridge(MeshData& mesh,bool mirror,
    const Material& skin,const Material& joint,
    const Material& nail,const Material& sleeve) {
    // Local +Y: forward.
    // Local -Z: above the cloth.
    // Cue channel: X=0, Z=-0.055.
    segment(mesh,
        {-0.035f,-0.28f,-0.095f},
        {-0.035f,-0.080f,-0.030f},
        0.030f,0.025f,skin,mirror);
    segment(mesh,
        {-0.035f,-0.32f,-0.110f},
        {-0.035f,-0.22f,-0.075f},
        0.034f,0.029f,sleeve,mirror);
    segment(mesh,
        {-0.035f,-0.090f,-0.030f},
        {-0.035f,-0.035f,-0.024f},
        0.025f,0.019f,skin,mirror);
    ellipsoid(mesh,
        {-0.035f,-0.035f,-0.026f},
        {0.038f,0.046f,0.019f},
        glm::mat3(1.0f),skin,mirror);
    const float positions[4] = {
        -0.008f,-0.027f,-0.046f,-0.064f
    };
    const float lengths[4] = {
        0.075f,0.082f,0.074f,0.059f
    };
    for (int i=0;i<4;++i) {
        float x = positions[i];
        float length = lengths[i];
        float radius = i==3 ? 0.0075f : 0.009f;
        float spread = (1.5f-i)*0.013f;
        glm::vec3 a(x,0.002f,-0.030f);
        glm::vec3 b(
            x+spread*0.35f,
            length*0.32f,-0.021f);
        glm::vec3 c(
            x+spread*0.75f,
            length*0.67f,-0.010f);
        glm::vec3 d(
            x+spread,
            length,-0.008f);
        segment(mesh,a,b,radius,radius,skin,mirror);
        segment(mesh,b,c,
            radius*0.92f,radius*0.92f,joint,mirror);
        segment(mesh,c,d,
            radius*0.80f,radius*0.80f,skin,mirror);
        ellipsoid(mesh,d+glm::vec3(0,-0.005f,-0.006f),
            {radius*0.70f,0.009f,0.002f},
            glm::mat3(1.0f),nail,mirror);
    }
    // Raised index support.
    segment(mesh,
        {-0.012f,-0.012f,-0.026f},
        {-0.013f,0.012f,-0.045f},
        0.010f,0.009f,skin,mirror);
    // Thumb forming an open V-shaped cue guide.
    glm::vec3 a(-0.013f,-0.052f,-0.025f);
    glm::vec3 b(0.015f,-0.035f,-0.027f);
    glm::vec3 c(0.019f,-0.010f,-0.042f);
    glm::vec3 d(0.014f,0.014f,-0.048f);
    segment(mesh,a,b,0.013f,0.012f,skin,mirror);
    segment(mesh,b,c,0.011f,0.010f,joint,mirror);
    segment(mesh,c,d,0.009f,0.009f,skin,mirror);
}
}

void Hand::build(MeshData& mesh,bool right,HandPose pose) {
    const Material skin{{0.60f,0.34f,0.22f},0.10f,24.0f};
    const Material joint{{0.58f,0.31f,0.20f},0.08f,20.0f};
    const Material nail{{0.75f,0.49f,0.39f},0.20f,40.0f};
    const Material sleeve{{0.035f,0.045f,0.065f},0.04f,8.0f};
    bool mirror = !right;
    if (pose==HandPose::Bridge) {
        buildBridge(mesh,mirror,skin,joint,nail,sleeve);
        return;
    }
    segment(mesh,{0,-0.27f,0.025f},{0,-0.065f,0},
        0.031f,0.025f,skin,mirror);
    segment(mesh,{0,-0.31f,0.03f},{0,-0.20f,0.018f},
        0.035f,0.030f,sleeve,mirror);
    segment(mesh,{0,-0.085f,0},{0,-0.035f,0},
        0.026f,0.019f,skin,mirror);
    ellipsoid(mesh,{0,0,0},{0.038f,0.050f,0.019f},
        glm::mat3(1.0f),skin,mirror);
    const float positions[4] = {
        -0.026f,-0.008f,0.010f,0.027f
    };
    const float lengths[4] = {
        0.073f,0.081f,0.075f,0.058f
    };
    for (int i=0;i<4;++i) {
        float x = positions[i];
        float length = lengths[i];
        float radius = i==3 ? 0.0075f : 0.009f;
        glm::vec3 a(x,0.035f,0);
        glm::vec3 b,c,d;
        if (pose==HandPose::Relaxed) {
            b = a+glm::vec3(x*0.10f,length*0.44f,0.005f);
            c = b+glm::vec3(0,length*0.32f,0.008f);
            d = c+glm::vec3(0,length*0.24f,0.010f);
        } else {
            float opening = pose==HandPose::CueGrip
                ? 0.018f : 0.024f;
            b = a+glm::vec3(0,length*0.30f,opening);
            c = b+glm::vec3(0,-length*0.10f,0.020f);
            d = c+glm::vec3(0,-length*0.28f,-0.006f);
        }
        segment(mesh,a,b,radius,radius,skin,mirror);
        segment(mesh,b,c,radius*0.92f,radius*0.92f,joint,mirror);
        segment(mesh,c,d,radius*0.80f,radius*0.80f,skin,mirror);
        if (pose==HandPose::Relaxed) {
            ellipsoid(mesh,d+glm::vec3(0,-0.006f,-0.006f),
                {radius*0.70f,0.009f,0.002f},
                glm::mat3(1.0f),nail,mirror);
        }
    }
    glm::vec3 a(-0.027f,-0.012f,0.004f);
    glm::vec3 b,c,d;
    if (pose==HandPose::Relaxed) {
        b = {-0.048f,0.004f,0.010f};
        c = {-0.057f,0.025f,0.017f};
        d = {-0.056f,0.043f,0.022f};
    } else {
        b = {-0.047f,0.010f,0.020f};
        c = {-0.035f,0.035f,0.042f};
        d = {-0.014f,0.043f,0.046f};
    }
    segment(mesh,a,b,0.013f,0.012f,skin,mirror);
    segment(mesh,b,c,0.011f,0.010f,skin,mirror);
    segment(mesh,c,d,0.009f,0.009f,skin,mirror);
}