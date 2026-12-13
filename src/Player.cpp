#include "Player.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <algorithm>
#include <cmath>
#include <utility>
#include <iostream>

static const char* objectVertexShader = R"(
#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec3 aColor;
layout(location=3) in float aSpecular;
layout(location=4) in float aShininess;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
out vec3 fragPosition;
out vec3 normal;
out vec3 materialColor;
out float specularStrength;
out float shininess;
void main() {
    vec4 world = model*vec4(aPosition,1.0);
    fragPosition = world.xyz;
    normal = mat3(transpose(inverse(model)))*aNormal;
    materialColor = aColor;
    specularStrength = aSpecular;
    shininess = aShininess;
    gl_Position = projection*view*world;
}
)";

static const char* objectFragmentShader = R"(
#version 330 core
in vec3 fragPosition;
in vec3 normal;
in vec3 materialColor;
in float specularStrength;
in float shininess;
uniform vec3 cameraPosition;
out vec4 FragColor;
const vec3 lights[4] = vec3[4](
    vec3(-2.5,2.30,-0.75),
    vec3(-2.5,2.30,0.75),
    vec3(2.5,2.30,-0.75),
    vec3(2.5,2.30,0.75)
);
void main() {
    vec3 N = normalize(normal);
    vec3 V = normalize(cameraPosition-fragPosition);
    vec3 result = materialColor*0.30;
    for (int i=0;i<4;++i) {
        vec3 delta = lights[i]-fragPosition;
        float d2 = max(dot(delta,delta),0.0001);
        vec3 L = delta*inversesqrt(d2);
        vec3 H = normalize(L+V);
        float diffuse = max(dot(N,L),0.0);
        float specular = 0.0;
        if (diffuse>0.0)
            specular = pow(max(dot(N,H),0.0),shininess)
                *specularStrength;
        float attenuation = 1.0/(1.0+0.35*d2);
        result += attenuation*vec3(1.0,0.96,0.90)*
            (materialColor*diffuse*1.4+vec3(specular));
    }
    result = result/(result+vec3(1.0));
    result = pow(result,vec3(1.0/2.2));
    FragColor = vec4(result,1.0);
}
)";

static const char* crosshairVertexShader = R"(
#version 330 core
layout(location=0) in vec3 aPosition;
uniform float aspect;
void main() {
    gl_Position = vec4(aPosition.x/aspect,aPosition.y,0.0,1.0);
}
)";

static const char* crosshairFragmentShader = R"(
#version 330 core
uniform vec3 color;
out vec4 FragColor;
void main() {
    FragColor = vec4(color,1.0);
}
)";

namespace {
glm::mat4 blendTransforms(
    const glm::mat4& a,const glm::mat4& b,float t) {
    glm::vec3 scaleA(
        glm::length(glm::vec3(a[0])),
        glm::length(glm::vec3(a[1])),
        glm::length(glm::vec3(a[2])));
    glm::vec3 scaleB(
        glm::length(glm::vec3(b[0])),
        glm::length(glm::vec3(b[1])),
        glm::length(glm::vec3(b[2])));
    glm::mat3 rotationA(
        glm::vec3(a[0])/scaleA.x,
        glm::vec3(a[1])/scaleA.y,
        glm::vec3(a[2])/scaleA.z);
    glm::mat3 rotationB(
        glm::vec3(b[0])/scaleB.x,
        glm::vec3(b[1])/scaleB.y,
        glm::vec3(b[2])/scaleB.z);
    glm::quat rotation = glm::normalize(glm::slerp(
        glm::quat_cast(rotationA),
        glm::quat_cast(rotationB),t));
    glm::vec3 position = glm::mix(
        glm::vec3(a[3]),glm::vec3(b[3]),t);
    glm::vec3 scale = glm::mix(scaleA,scaleB,t);
    glm::mat4 model = glm::mat4_cast(rotation);
    model[3] = glm::vec4(position,1.0f);
    return glm::scale(model,scale);
}
}

Player::Player(std::vector<Cue> cues,
    std::vector<Chalk> chalks,
    std::vector<ChalkSurface> surfaces)
    : cues(std::move(cues)),
      chalks(std::move(chalks)),
      surfaces(std::move(surfaces)),
      shader(objectVertexShader,objectFragmentShader),
      crosshairShader(
          crosshairVertexShader,crosshairFragmentShader) {
    MeshData data;
    Cue::build(data);
    cueMesh = std::make_unique<Mesh>(data);
    data = MeshData{};
    Chalk::build(data);
    chalkMesh = std::make_unique<Mesh>(data);
    data = MeshData{};
    Hand::build(data,true,HandPose::Relaxed);
    rightHand = std::make_unique<Mesh>(data);
    data = MeshData{};
    Hand::build(data,false,HandPose::Relaxed);
    leftHand = std::make_unique<Mesh>(data);
    data = MeshData{};
    Hand::build(data,true,HandPose::CueGrip);
    rightGrip = std::make_unique<Mesh>(data);
    data = MeshData{};
    Hand::build(data,false,HandPose::ChalkGrip);
    leftGrip = std::make_unique<Mesh>(data);
    data = MeshData{};
    Hand::build(data,false,HandPose::Bridge);
    leftBridge = std::make_unique<Mesh>(data);
    const float vertices[] = {
        -0.010f,0.0f,0.0f,
        -0.003f,0.0f,0.0f,
         0.003f,0.0f,0.0f,
         0.010f,0.0f,0.0f,
         0.0f,-0.010f,0.0f,
         0.0f,-0.003f,0.0f,
         0.0f,0.003f,0.0f,
         0.0f,0.010f,0.0f
    };
    glGenVertexArrays(1,&crosshairVao);
    glGenBuffers(1,&crosshairVbo);
    glBindVertexArray(crosshairVao);
    glBindBuffer(GL_ARRAY_BUFFER,crosshairVbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),
        vertices,GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,
        3*sizeof(float),nullptr);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER,0);
}

Player::~Player() {
    glDeleteBuffers(1,&crosshairVbo);
    glDeleteVertexArrays(1,&crosshairVao);
}

bool Player::hasCue() const {
    return heldCue>=0;
}

bool Player::hasChalk() const {
    return heldChalk>=0;
}

void Player::setShootingPose(
    const ShootingPose& pose,bool active,float dt) {
    shootingActive = active && pose.valid &&
        hasCue() && !hasChalk();
    if (shootingActive)
        shootingPose = pose;
    float target = shootingActive ? 1.0f : 0.0f;
    shootingBlend += (target-shootingBlend)*
        (1.0f-std::exp(-9.0f*dt));
    if (std::abs(shootingBlend-target)<0.001f)
        shootingBlend = target;
}

bool Player::validChalkPosition(
    const glm::vec3& position) const {
    constexpr float margin = Chalk::size*0.5f+0.001f;
    constexpr float separation = Chalk::size+0.003f;
    bool supported = false;
    for (const ChalkSurface& surface : surfaces) {
        if (std::abs(position.y-surface.height)>0.001f)
            continue;
        if (surface.contains(position,margin)) {
            supported = true;
            break;
        }
    }
    if (!supported) return false;
    for (const Chalk& chalk : chalks) {
        if (chalk.held) continue;
        glm::vec3 delta = position-chalk.position;
        if (std::abs(delta.y)<Chalk::size &&
            std::abs(delta.x)<separation &&
            std::abs(delta.z)<separation) {
            return false;
        }
    }
    return true;
}

Player::Target Player::findTarget(const Ray& ray) const {
    Target target;
    float distance;
    for (int i=0;i<static_cast<int>(cues.size());++i) {
        const Cue& cue = cues[i];
        if (heldCue>=0 && heldCue!=i)
            continue;
        glm::vec3 minimum = cue.homePosition+
            glm::vec3(-0.028f,0,-0.028f);
        glm::vec3 maximum = cue.homePosition+
            glm::vec3(0.028f,Cue::length,0.028f);
        if (Interaction::intersectBox(ray,minimum,maximum,
            target.distance,distance)) {
            target = {
                ObjectType::Cue,i,distance,cue.homePosition
            };
        }
    }
    if (!hasChalk()) {
        for (int i=0;i<static_cast<int>(chalks.size());++i) {
            const Chalk& chalk = chalks[i];
            if (chalk.held) continue;
            glm::vec3 minimum = chalk.position+
                glm::vec3(-0.035f,-0.008f,-0.035f);
            glm::vec3 maximum = chalk.position+
                glm::vec3(0.035f,0.055f,0.035f);
            if (Interaction::intersectBox(ray,minimum,maximum,
                target.distance,distance)) {
                target = {
                    ObjectType::Chalk,i,distance,chalk.position
                };
            }
        }
    }
    if (hasChalk() && ray.direction.y<-0.00001f) {
        for (const ChalkSurface& surface : surfaces) {
            float t = (surface.height-ray.origin.y)/
                ray.direction.y;
            if (t<0.0f || t>target.distance)
                continue;
            glm::vec3 point = ray.origin+ray.direction*t;
            point.y = surface.height;
            if (!surface.contains(point,Chalk::size*0.5f+0.001f))
                continue;
            if (!validChalkPosition(point))
                continue;
            target = {
                ObjectType::PlaceChalk,heldChalk,t,point
            };
        }
    }
    return target;
}

void Player::interact(const Target& target) {
    switch (target.type) {
        case ObjectType::Cue:
            if (!hasCue()) {
                heldCue = target.index;
                cues[heldCue].held = true;
                std::cout << "Cue picked up\n";
            } else if (heldCue==target.index) {
                cues[heldCue].held = false;
                heldCue = -1;
                std::cout << "Cue returned\n";
            }
            break;
        case ObjectType::Chalk:
            if (!hasChalk()) {
                heldChalk = target.index;
                chalks[heldChalk].held = true;
                std::cout << "Chalk picked up\n";
            }
            break;
        case ObjectType::PlaceChalk:
            if (hasChalk() && validChalkPosition(target.position)) {
                chalks[heldChalk].position = target.position;
                chalks[heldChalk].held = false;
                std::cout << "Chalk placed at: "
                    << target.position.x << ", "
                    << target.position.y << ", "
                    << target.position.z << '\n';
                heldChalk = -1;
            }
            break;
        case ObjectType::None:
            break;
    }
}

void Player::update(GLFWwindow* window,
    const glm::mat4& view,float dt) {
    bool currentF =
        glfwGetKey(window,GLFW_KEY_F)==GLFW_PRESS;
    if (currentF && !previousF &&
        !shootingActive && shootingBlend==0.0f) {
        interact(findTarget(Interaction::cameraRay(view)));
    }
    previousF = currentF;
    bool walking = !shootingActive && (
        glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS ||
        glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS ||
        glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS ||
        glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS);
    float target = walking ? 1.0f : 0.0f;
    movement += (target-movement)*
        (1.0f-std::exp(-8.0f*dt));
    animationTime += dt*(walking ? 8.0f : 2.0f);
}

void Player::drawObject(const Mesh& mesh,
    const glm::mat4& model) {
    shader.setMat4("model",model);
    mesh.draw();
}

void Player::drawCrosshair(bool available) {
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT,viewport);
    float aspect = viewport[3]>0
        ? static_cast<float>(viewport[2])/viewport[3]
        : 1.0f;
    glDisable(GL_DEPTH_TEST);
    crosshairShader.use();
    crosshairShader.setFloat("aspect",aspect);
    crosshairShader.setVec3("color",
        available ? glm::vec3(0.35f,1.0f,0.45f)
                  : glm::vec3(0.85f));
    glBindVertexArray(crosshairVao);
    glDrawArrays(GL_LINES,0,8);
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
}

void Player::draw(const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& cameraPosition) {
    shader.use();
    shader.setMat4("view",view);
    shader.setMat4("projection",projection);
    shader.setVec3("cameraPosition",cameraPosition);
    const glm::mat4 identity(1.0f);
    // Stored cues and chalks.
    for (const Cue& cue : cues) {
        if (!cue.held)
            drawObject(*cueMesh,
                glm::translate(identity,cue.homePosition));
    }
    for (const Chalk& chalk : chalks) {
        if (!chalk.held)
            drawObject(*chalkMesh,
                glm::translate(identity,chalk.position));
    }
    glm::mat4 cameraWorld = glm::inverse(view);
    float bob = std::sin(animationTime)*0.008f*movement;
    float sway = std::cos(animationTime*0.5f)*0.006f*movement;
    float breathing = std::sin(animationTime*0.5f)*0.002f;
    glm::mat4 rightModel = glm::translate(cameraWorld,
        {0.22f+sway,-0.25f+bob+breathing,-0.48f});
    rightModel = glm::rotate(rightModel,
        glm::radians(-18.0f),{1,0,0});
    rightModel = glm::rotate(rightModel,
        glm::radians(-12.0f),{0,0,1});
    glm::mat4 leftModel = glm::translate(cameraWorld,
        {-0.22f+sway,-0.25f-bob+breathing,-0.45f});
    leftModel = glm::rotate(leftModel,
        glm::radians(-12.0f),{1,0,0});
    leftModel = glm::rotate(leftModel,
        glm::radians(15.0f),{0,0,1});
    // Shooting pose: preserve the scene depth buffer.
    if (hasCue() && shootingPose.valid &&
        shootingBlend>0.0f) {
        float t = shootingBlend;
        t = t*t*(3.0f-2.0f*t);
        glm::mat4 normalCue = glm::translate(
            rightModel,{0.0f,-0.27f,0.029f});
        glm::mat4 cueModel = blendTransforms(
            normalCue,shootingPose.cueModel,t);
        // Keep the right-hand grip attached to the cue.
        glm::mat4 gripModel = glm::translate(
            cueModel,{0.0f,0.27f,-0.029f});
        float gripOffset = glm::mix(0.27f,0.22f,t);
        gripModel = glm::translate(
            cueModel,{0.0f,gripOffset,-0.029f});
        glm::mat4 bridgeModel = blendTransforms(
            leftModel,shootingPose.leftModel,t);
        drawObject(*cueMesh,cueModel);
        drawObject(*rightGrip,gripModel);
        if (t<0.5f) {
            drawObject(*leftHand,bridgeModel);
        } else {
            drawObject(*leftBridge,bridgeModel);
        }
        return;
    }
    // Normal first-person rendering.
    glClear(GL_DEPTH_BUFFER_BIT);
    if (hasCue()) {
        drawObject(*rightGrip,rightModel);
        glm::mat4 cueModel = glm::translate(
            rightModel,{0.0f,-0.27f,0.029f});
        drawObject(*cueMesh,cueModel);
    } else {
        glm::mat4 relaxed = glm::translate(
            rightModel,{0,-0.065f,0});
        drawObject(*rightHand,relaxed);
    }
    if (hasChalk()) {
        drawObject(*leftGrip,leftModel);
        glm::mat4 chalkModel = glm::translate(
            leftModel,{0.005f,0.025f,0.032f});
        drawObject(*chalkMesh,chalkModel);
    } else {
        glm::mat4 relaxed = glm::translate(
            leftModel,{0,-0.065f,0});
        drawObject(*leftHand,relaxed);
    }
    Target target = findTarget(Interaction::cameraRay(view));
    drawCrosshair(target.type!=ObjectType::None);
}