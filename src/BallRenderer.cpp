#include "BallRenderer.hpp"
#include <glm/gtc/constants.hpp>
#include <cmath>
#include <cstddef>
#include <cstdint>

static const char* ballVertexShader = R"(
#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=1) in vec4 aPositionRadius;
layout(location=2) in vec4 aColorNumber;
layout(location=3) in vec4 aOrientation;
layout(location=4) in vec4 aProperties;

uniform mat4 view;
uniform mat4 projection;

out vec3 fragPosition;
out vec3 normal;
out vec3 localPosition;
flat out vec3 ballColor;
flat out int ballNumber;
flat out int striped;

vec3 rotateVector(vec3 v,vec4 q) {
    return v+2.0*cross(q.xyz,cross(q.xyz,v)+q.w*v);
}

void main() {
    vec3 rotated = rotateVector(aPosition,aOrientation);
    fragPosition = aPositionRadius.xyz+rotated*aPositionRadius.w;
    normal = rotated;
    localPosition = aPosition;
    ballColor = aColorNumber.rgb;
    ballNumber = int(aColorNumber.w+0.5);
    striped = int(aProperties.x+0.5);
    gl_Position = projection*view*vec4(fragPosition,1.0);
}
)";

static const char* ballFragmentShader = R"(
#version 330 core
in vec3 fragPosition;
in vec3 normal;
in vec3 localPosition;
flat in vec3 ballColor;
flat in int ballNumber;
flat in int striped;

uniform vec3 cameraPosition;
out vec4 FragColor;

const vec3 lights[4] = vec3[4](
    vec3(-2.5,2.30,-0.75),
    vec3(-2.5,2.30,0.75),
    vec3(2.5,2.30,-0.75),
    vec3(2.5,2.30,0.75)
);

float segment(vec2 p,vec2 a,vec2 b) {
    vec2 ab = b-a;
    float t = clamp(dot(p-a,ab)/dot(ab,ab),0.0,1.0);
    float d = length(p-a-t*ab);
    return 1.0-smoothstep(0.045,0.075,d);
}

float digit(vec2 p,int number) {
    const int masks[10] = int[10](
        63,6,91,79,102,109,125,7,127,111
    );

    int mask = masks[clamp(number,0,9)];
    float value = 0.0;

    if ((mask&1)!=0)
        value = max(value,segment(p,vec2(-0.25,0.5),vec2(0.25,0.5)));
    if ((mask&2)!=0)
        value = max(value,segment(p,vec2(0.25,0.5),vec2(0.25,0.0)));
    if ((mask&4)!=0)
        value = max(value,segment(p,vec2(0.25,0.0),vec2(0.25,-0.5)));
    if ((mask&8)!=0)
        value = max(value,segment(p,vec2(-0.25,-0.5),vec2(0.25,-0.5)));
    if ((mask&16)!=0)
        value = max(value,segment(p,vec2(-0.25,0.0),vec2(-0.25,-0.5)));
    if ((mask&32)!=0)
        value = max(value,segment(p,vec2(-0.25,0.5),vec2(-0.25,0.0)));
    if ((mask&64)!=0)
        value = max(value,segment(p,vec2(-0.25,0.0),vec2(0.25,0.0)));

    return value;
}

float numberPattern(vec2 p,int number) {
    if (number<10)
        return digit(p,number);

    return max(
        digit(p+vec2(0.36,0.0),number/10),
        digit(p-vec2(0.36,0.0),number%10)
    );
}

vec3 surfaceColor(vec3 p) {
    vec3 white = vec3(0.95,0.95,0.92);
    vec3 color = ballColor;

    if (striped==1) {
        float band = 1.0-smoothstep(0.47,0.49,abs(p.z));
        color = mix(white,ballColor,band);
    }

    if (ballNumber>0 && abs(p.y)>0.88) {
        float disk = smoothstep(0.88,0.895,abs(p.y));
        color = mix(color,white,disk);

        vec2 uv = vec2(p.x,p.z)*2.7;
        if (p.y<0.0)
            uv.x = -uv.x;

        float ink = numberPattern(uv,ballNumber)*disk;
        color = mix(color,vec3(0.008),ink);
    }

    return color;
}

void main() {
    vec3 N = normalize(normal);
    vec3 V = normalize(cameraPosition-fragPosition);
    vec3 material = surfaceColor(normalize(localPosition));
    vec3 result = material*0.30;

    for (int i=0;i<4;++i) {
        vec3 delta = lights[i]-fragPosition;
        float d2 = max(dot(delta,delta),0.0001);
        vec3 L = delta*inversesqrt(d2);
        vec3 H = normalize(L+V);

        float diffuse = max(dot(N,L),0.0);
        float specular = 0.0;

        if (diffuse>0.0)
            specular = pow(max(dot(N,H),0.0),128.0)*0.85;

        float attenuation = 1.0/(1.0+0.35*d2);
        result += attenuation*vec3(1.0,0.96,0.90)*
            (material*diffuse*1.4+vec3(specular));
    }

    result = result/(result+vec3(1.0));
    result = pow(result,vec3(1.0/2.2));
    FragColor = vec4(result,1.0);
}
)";

BallRenderer::BallRenderer()
    : shader(ballVertexShader,ballFragmentShader) {
    buildSphere();
    instances.reserve(32);
}

BallRenderer::~BallRenderer() {
    glDeleteBuffers(1,&instanceVbo);
    glDeleteBuffers(1,&ebo);
    glDeleteBuffers(1,&vbo);
    glDeleteVertexArrays(1,&vao);
}

void BallRenderer::buildSphere() {
    constexpr int stacks = 32;
    constexpr int slices = 48;

    std::vector<glm::vec3> vertices;
    std::vector<std::uint32_t> indices;

    vertices.reserve((stacks+1)*(slices+1));
    indices.reserve(stacks*slices*6);

    for (int i=0;i<=stacks;++i) {
        float theta = glm::pi<float>()*i/stacks;
        float y = std::cos(theta);
        float r = std::sin(theta);

        for (int j=0;j<=slices;++j) {
            float phi = glm::two_pi<float>()*j/slices;
            vertices.emplace_back(
                r*std::cos(phi),y,r*std::sin(phi));
        }
    }

    for (int i=0;i<stacks;++i) {
        for (int j=0;j<slices;++j) {
            std::uint32_t a = i*(slices+1)+j;
            std::uint32_t b = a+slices+1;

            if (i!=0)
                indices.insert(indices.end(),{a,a+1,b});

            if (i!=stacks-1)
                indices.insert(indices.end(),{a+1,b+1,b});
        }
    }

    indexCount = static_cast<GLsizei>(indices.size());

    glGenVertexArrays(1,&vao);
    glGenBuffers(1,&vbo);
    glGenBuffers(1,&ebo);
    glGenBuffers(1,&instanceVbo);

    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,
        vertices.size()*sizeof(glm::vec3),
        vertices.data(),GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,
        sizeof(glm::vec3),nullptr);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
        indices.size()*sizeof(std::uint32_t),
        indices.data(),GL_STATIC_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER,instanceVbo);
    glBufferData(GL_ARRAY_BUFFER,
        32*sizeof(Instance),nullptr,GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1,4,GL_FLOAT,GL_FALSE,sizeof(Instance),
        reinterpret_cast<void*>(offsetof(Instance,positionRadius)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2,4,GL_FLOAT,GL_FALSE,sizeof(Instance),
        reinterpret_cast<void*>(offsetof(Instance,colorNumber)));

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3,4,GL_FLOAT,GL_FALSE,sizeof(Instance),
        reinterpret_cast<void*>(offsetof(Instance,orientation)));

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4,4,GL_FLOAT,GL_FALSE,sizeof(Instance),
        reinterpret_cast<void*>(offsetof(Instance,properties)));

    for (GLuint i=1;i<=4;++i)
        glVertexAttribDivisor(i,1);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER,0);
}

void BallRenderer::draw(const std::vector<Ball>& balls,
    const glm::mat4& view,const glm::mat4& projection,
    const glm::vec3& cameraPosition) {
    instances.clear();

    for (const Ball& ball : balls) {
        if (!ball.active) continue;

        glm::quat q = glm::normalize(ball.orientation);

        instances.push_back({
            glm::vec4(ball.position,ball.radius),
            glm::vec4(ball.color,static_cast<float>(ball.number)),
            glm::vec4(q.x,q.y,q.z,q.w),
            glm::vec4(ball.striped ? 1.0f : 0.0f,0.0f,0.0f,0.0f)
        });
    }

    if (instances.empty()) return;

    glBindBuffer(GL_ARRAY_BUFFER,instanceVbo);
    glBufferData(GL_ARRAY_BUFFER,
        instances.size()*sizeof(Instance),
        instances.data(),GL_DYNAMIC_DRAW);

    shader.use();
    shader.setMat4("view",view);
    shader.setMat4("projection",projection);
    shader.setVec3("cameraPosition",cameraPosition);

    glBindVertexArray(vao);
    glDrawElementsInstanced(GL_TRIANGLES,indexCount,
        GL_UNSIGNED_INT,nullptr,
        static_cast<GLsizei>(instances.size()));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER,0);
}