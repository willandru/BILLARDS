#pragma once
#include "Cue.hpp"
#include "Chalk.hpp"
#include "Hand.hpp"
#include "Mesh.hpp"
#include "Shader.hpp"
#include "Interaction.hpp"
#include "ShootingPose.hpp"
#include <GLFW/glfw3.h>
#include <memory>
#include <vector>

class Player {
public:
    Player(std::vector<Cue> cues,
        std::vector<Chalk> chalks,
        std::vector<ChalkSurface> surfaces);
    ~Player();
    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;
    void update(GLFWwindow* window,
        const glm::mat4& view,float dt);
    void draw(const glm::mat4& view,
        const glm::mat4& projection,
        const glm::vec3& cameraPosition);
    void setShootingPose(
        const ShootingPose& pose,bool active,float dt);
    bool hasCue() const;
    bool hasChalk() const;
private:
    enum class ObjectType {
        None,Cue,Chalk,PlaceChalk
    };
    struct Target {
        ObjectType type = ObjectType::None;
        int index = -1;
        float distance = 1.5f;
        glm::vec3 position{0.0f};
    };
    std::vector<Cue> cues;
    std::vector<Chalk> chalks;
    std::vector<ChalkSurface> surfaces;
    int heldCue = -1;
    int heldChalk = -1;
    bool previousF = false;
    float animationTime = 0.0f;
    float movement = 0.0f;
    ShootingPose shootingPose;
    bool shootingActive = false;
    float shootingBlend = 0.0f;
    Shader shader;
    std::unique_ptr<Mesh> cueMesh;
    std::unique_ptr<Mesh> chalkMesh;
    std::unique_ptr<Mesh> rightHand;
    std::unique_ptr<Mesh> leftHand;
    std::unique_ptr<Mesh> rightGrip;
    std::unique_ptr<Mesh> leftGrip;
    std::unique_ptr<Mesh> leftBridge;
    GLuint crosshairVao = 0;
    GLuint crosshairVbo = 0;
    Shader crosshairShader;
    Target findTarget(const Ray& ray) const;
    bool validChalkPosition(
        const glm::vec3& position) const;
    void interact(const Target& target);
    void drawObject(
        const Mesh& mesh,const glm::mat4& model);
    void drawCrosshair(bool available);
};