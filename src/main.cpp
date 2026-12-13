#include "Window.hpp"
#include "Camera.hpp"
#include "Shader.hpp"
#include "Mesh.hpp"
#include "Table.hpp"
#include "Room.hpp"
#include "Collision.hpp"
#include "Ball.hpp"
#include "BallRenderer.hpp"
#include "CueRack.hpp"
#include "Chalk.hpp"
#include "Player.hpp"
#include "Physics.hpp"
#include "Shooting.hpp"
#include "ShootingPose.hpp"
#include "AimController.hpp"
#include "StrokeController.hpp"
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <exception>
#include <vector>
#include <utility>

static const char* vertexShaderSource = R"(
#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec3 aColor;
layout(location=3) in float aSpecular;
layout(location=4) in float aShininess;
out vec3 fragPosition;
out vec3 normal;
out vec3 materialColor;
out float specularStrength;
out float shininess;
uniform mat4 view;
uniform mat4 projection;
void main() {
    fragPosition = aPosition;
    normal = aNormal;
    materialColor = aColor;
    specularStrength = aSpecular;
    shininess = aShininess;
    gl_Position = projection*view*vec4(aPosition,1.0);
}
)";

static const char* fragmentShaderSource = R"(
#version 330 core
in vec3 fragPosition;
in vec3 normal;
in vec3 materialColor;
in float specularStrength;
in float shininess;
out vec4 FragColor;
uniform vec3 cameraPosition;
const vec3 lights[4] = vec3[4](
    vec3(-2.5,2.30,-0.75),
    vec3(-2.5,2.30,0.75),
    vec3(2.5,2.30,-0.75),
    vec3(2.5,2.30,0.75)
);
vec3 calculateLight(vec3 lightPosition,vec3 N,vec3 V) {
    vec3 delta = lightPosition-fragPosition;
    float d2 = max(dot(delta,delta),0.0001);
    vec3 L = delta*inversesqrt(d2);
    vec3 H = normalize(L+V);
    float diffuse = max(dot(N,L),0.0);
    float specular = 0.0;
    if (diffuse>0.0)
        specular = pow(max(dot(N,H),0.0),shininess)
            *specularStrength;
    float attenuation = 1.0/(1.0+0.35*d2);
    vec3 lightColor = vec3(1.0,0.96,0.90);
    return attenuation*lightColor*
        (materialColor*diffuse*1.4+vec3(specular));
}
void main() {
    vec3 N = normalize(normal);
    vec3 V = normalize(cameraPosition-fragPosition);
    vec3 result = materialColor*0.30;
    for (int i=0;i<4;++i)
        result += calculateLight(lights[i],N,V);
    result = result/(result+vec3(1.0));
    result = pow(result,vec3(1.0/2.2));
    FragColor = vec4(result,1.0);
}
)";

static bool keyPressed(
    GLFWwindow* window,int key,bool& previous) {
    bool current =
        glfwGetKey(window,key)==GLFW_PRESS;
    bool pressed = current && !previous;
    previous = current;
    return pressed;
}

static const char* shootingStateName(
    ShootingState state) {
    switch (state) {
        case ShootingState::Standing:
            return "Standing";
        case ShootingState::Entering:
            return "Entering";
        case ShootingState::Aiming:
            return "Aiming";
        case ShootingState::Exiting:
            return "Exiting";
    }
    return "Unknown";
}

static const Ball* findBall(
    const std::vector<Ball>& balls,int id) {
    for (const Ball& ball : balls) {
        if (ball.id==id && ball.active)
            return &ball;
    }
    return nullptr;
}

int main() {
    try {
        constexpr float roomWidth = 10.0f;
        constexpr float roomLength = 8.0f;
        constexpr float roomHeight = 3.0f;
        Window window(1280,720,"Billards");
        Camera camera;
        Shader shader(
            vertexShaderSource,fragmentShaderSource);

        const glm::vec3 caromPosition(-2.5f,0,0);
        const glm::vec3 poolPosition(2.5f,0,0);
        const TableConfig caromConfig =
            TableConfig::threeCushion();
        const TableConfig poolConfig =
            TableConfig::eightBall();

        Room room(roomWidth,roomLength,roomHeight);
        Table carom(caromPosition,caromConfig);
        Table pool(poolPosition,poolConfig);
        CueRack rack({
            0.0f,0.35f,-roomLength*0.5f+0.005f
        });

        Collision collision(
            roomWidth,roomLength,0.25f);
        collision.addObstacle(
            carom.getCenter(),carom.getOuterSize());
        collision.addObstacle(
            pool.getCenter(),pool.getOuterSize());

        MeshData data;
        room.build(data);
        carom.build(data);
        pool.build(data);
        rack.build(data);
        Mesh scene(data);

        std::vector<Ball> balls =
            BallFactory::threeCushion(
                caromPosition,caromConfig.height);

        const std::size_t caromCount = balls.size();

        std::vector<Ball> poolBalls =
            BallFactory::eightBall(
                poolPosition,poolConfig.height);

        const std::size_t poolCount = poolBalls.size();

        balls.insert(
            balls.end(),poolBalls.begin(),poolBalls.end());

        BallRenderer ballRenderer;

        PhysicsConfig physicsConfig;
        physicsConfig.gravity = 9.81f;
        physicsConfig.ballRestitution = 0.95f;
        physicsConfig.cushionRestitution = 0.80f;
        physicsConfig.ballFriction = 0.06f;
        physicsConfig.cushionFriction = 0.14f;
        physicsConfig.slidingFriction = 0.20f;
        physicsConfig.rollingResistance = 0.015f;
        physicsConfig.spinDeceleration = 5.0f;
        physicsConfig.solverIterations = 6;

        Physics physics(balls,physicsConfig);

        physics.addTable(
            caromPosition,caromConfig,0,caromCount);

        physics.addTable(
            poolPosition,poolConfig,caromCount,poolCount);

        std::vector<ChalkSurface> surfaces =
            ChalkPlacement::createSurfaces(
                caromPosition,caromConfig);

        std::vector<ChalkSurface> poolSurfaces =
            ChalkPlacement::createSurfaces(
                poolPosition,poolConfig);

        surfaces.insert(
            surfaces.end(),
            poolSurfaces.begin(),poolSurfaces.end());

        Player player(
            rack.createCues(),
            Chalk::create(
                caromPosition,caromConfig.height,
                poolPosition,poolConfig.height),
            std::move(surfaces));

        ShootingConfig shootingConfig;
        shootingConfig.maximumDistance = 0.85f;
        shootingConfig.maximumBallDistance = 2.50f;
        shootingConfig.eyeHeightAboveCloth = 0.25f;
        shootingConfig.transitionSpeed = 9.0f;

        Shooting shooting(shootingConfig);

        shooting.addTable(
            caromPosition,caromConfig,0);

        shooting.addTable(
            poolPosition,poolConfig,3);

        AimConfig aimConfig;
        aimConfig.yawSensitivity = 0.08f;
        aimConfig.pitchSensitivity = 0.06f;
        aimConfig.maximumYaw = 35.0f;
        aimConfig.minimumElevation = 0.0f;
        aimConfig.maximumElevation = 35.0f;
        aimConfig.contactSpeed = 0.65f;
        aimConfig.maximumContactOffset = 0.65f;

        AimController aim(aimConfig);

        StrokeConfig strokeConfig;
        strokeConfig.sensitivity = 0.00075f;
        strokeConfig.maximumRetraction = 0.25f;
        strokeConfig.maximumVelocity = 6.0f;
        strokeConfig.minimumVelocity = 0.05f;
        strokeConfig.restitution = 0.75f;
        strokeConfig.returnSpeed = 15.0f;

        StrokeController stroke(strokeConfig);

        ShootingPose currentPose;
        glm::vec3 aimOrigin(0.0f);

        bool aimBlocked = false;
        bool previousShooting = false;
        bool previousStrokeButton = false;

        std::cout
            << "Billards initialized successfully\n"
            << "OpenGL: " << glGetString(GL_VERSION) << '\n'
            << "Static vertices: " << data.vertices.size() << '\n'
            << "Static triangles: " << data.indices.size()/3 << '\n'
            << "Billiard balls: " << balls.size() << '\n'
            << "Cues: 6\n"
            << "Chalks: 3\n"
            << "Physics frequency: 480 Hz\n"
            << "\nControls:\n"
            << "1: Carom test shot\n"
            << "2: Pool break shot\n"
            << "3: Carom side spin test\n"
            << "R: Reset balls\n"
            << "F: Accessory interaction\n"
            << "Right mouse: Shooting stance\n"
            << "\nAiming controls:\n"
            << "Mouse X: Cue direction\n"
            << "Mouse Y: Cue elevation\n"
            << "W/S: Vertical contact offset\n"
            << "A/D: Horizontal contact offset\n"
            << "C: Center contact point\n"
            << "\nStroke controls:\n"
            << "Hold left mouse: Stroke mode\n"
            << "Mouse backward: Retract cue\n"
            << "Mouse forward: Strike ball\n"
            << "Release left mouse: Return to aiming\n";

        MeshData{}.vertices.swap(data.vertices);
        MeshData{}.indices.swap(data.indices);

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);
        glEnable(GL_MULTISAMPLE);
        glDisable(GL_FRAMEBUFFER_SRGB);

        GLFWwindow* handle = window.getHandle();

        bool vsync = true;
        bool previousV = false;
        bool previous1 = false;
        bool previous2 = false;
        bool previous3 = false;
        bool previousR = false;

        glfwSwapInterval(1);

        double lastTime = glfwGetTime();
        double fpsTimer = lastTime;
        int frames = 0;

        while (!window.shouldClose()) {
            double now = glfwGetTime();

            double frameDt =
                std::clamp(now-lastTime,0.0,0.10);

            float dt = static_cast<float>(frameDt);
            lastTime = now;

            window.pollEvents();

            if (glfwGetKey(handle,GLFW_KEY_ESCAPE)
                ==GLFW_PRESS) {
                glfwSetWindowShouldClose(
                    handle,GLFW_TRUE);
            }

            if (keyPressed(handle,GLFW_KEY_V,previousV)) {
                vsync = !vsync;
                glfwSwapInterval(vsync ? 1 : 0);
            }

            bool resetPressed =
                keyPressed(handle,GLFW_KEY_R,previousR);

            bool caromPressed =
                keyPressed(handle,GLFW_KEY_1,previous1);

            bool poolPressed =
                keyPressed(handle,GLFW_KEY_2,previous2);

            bool spinPressed =
                keyPressed(handle,GLFW_KEY_3,previous3);

            if (!shooting.isActive()) {
                if (resetPressed) {
                    physics.reset();
                    stroke.reset();
                    std::cout << "Balls reset\n";
                }

                if (caromPressed && !physics.isMoving(0)) {
                    glm::vec3 direction = glm::normalize(
                        glm::vec3(0.18f,0.0f,-1.42f));

                    physics.strike(
                        0,direction*balls[0].mass*3.0f);
                }

                if (poolPressed && !physics.isMoving(1)) {
                    glm::vec3 direction(0,0,-1);

                    physics.strike(
                        3,direction*
                        balls[caromCount].mass*5.0f);
                }

                if (spinPressed && !physics.isMoving(0)) {
                    glm::vec3 direction = glm::normalize(
                        glm::vec3(0.65f,0.0f,-1.0f));

                    glm::vec3 lateral = glm::normalize(
                        glm::cross(
                            glm::vec3(0,1,0),direction));

                    float radius = balls[0].radius;

                    glm::vec3 offset =
                        -direction*radius*0.8660254f+
                        lateral*radius*0.50f;

                    physics.strike(
                        0,direction*balls[0].mass*3.5f,
                        offset);
                }
            }

            // Advance the existing billiard simulation.
            physics.update(frameDt);

            bool canAim =
                player.hasCue() && !player.hasChalk();

            // Prevent repeated strikes in the same stance.
            if (stroke.hasImpacted() &&
                shooting.isActive()) {
                canAim = false;
            }

            shooting.update(
                handle,camera,balls,canAim,dt);

            bool poseActive =
                shooting.getState()==ShootingState::Entering ||
                shooting.getState()==ShootingState::Aiming;

            // Initialize a new shooting session.
            if (poseActive && !previousShooting) {
                currentPose = ShootingPose{};
                aimOrigin = camera.getPosition();
                aimBlocked = false;
                aim.end();
                stroke.reset();

                const Ball* cueBall =
                    findBall(balls,shooting.getCueBallId());

                if (cueBall) {
                    int tableIndex =
                        shooting.getTableIndex();

                    const glm::vec3& origin =
                        tableIndex==0 ?
                        caromPosition : poolPosition;

                    const TableConfig& config =
                        tableIndex==0 ?
                        caromConfig : poolConfig;

                    currentPose = ShootingPose::calculate(
                        *cueBall,aimOrigin,origin,config);

                    if (currentPose.valid) {
                        std::cout
                            << "Shooting pose ready\n"
                            << "Cue elevation: "
                            << currentPose.elevation
                            << " degrees\n";
                    } else {
                        std::cout
                            << "Invalid bridge position. "
                            << "Exit stance and reposition.\n";
                    }
                }
            }

            ShootingPose renderPose = currentPose;

            bool strokeButton =
                glfwGetMouseButton(
                    handle,GLFW_MOUSE_BUTTON_LEFT)
                    ==GLFW_PRESS;

            if (shooting.isAiming()) {
                if (!aim.isActive()) {
                    aim.begin(
                        handle,
                        currentPose.valid ?
                        currentPose.elevation : 5.0f);
                }

                const Ball* cueBall =
                    findBall(balls,shooting.getCueBallId());

                if (cueBall) {
                    int tableIndex =
                        shooting.getTableIndex();

                    const glm::vec3& origin =
                        tableIndex==0 ?
                        caromPosition : poolPosition;

                    const TableConfig& config =
                        tableIndex==0 ?
                        caromConfig : poolConfig;

                    if (!strokeButton) {
                        // Prevent cursor jumps after a stroke.
                        if (previousStrokeButton)
                            aim.synchronizeMouse(handle);

                        aim.update(handle,dt);

                        ShootingPose candidate =
                            ShootingPose::calculate(
                                *cueBall,
                                aimOrigin,
                                origin,
                                config,
                                aim.getYaw(),
                                aim.getElevation(),
                                aim.getContact());

                        aimBlocked = !candidate.valid;

                        if (candidate.valid)
                            currentPose = candidate;

                        // Return the cue without striking.
                        stroke.update(
                            handle,currentPose,*cueBall,
                            physics,tableIndex,dt);

                    } else {
                        // Freeze all aiming variables.
                        aim.synchronizeMouse(handle);

                        if (!aimBlocked &&
                            currentPose.valid) {

                            bool impact = stroke.update(
                                handle,
                                currentPose,
                                *cueBall,
                                physics,
                                tableIndex,dt);

                            if (impact) {
                                std::cout
                                    << "\n--- BALL IMPACT ---\n"
                                    << "Ball ID: "
                                    << cueBall->id << '\n'
                                    << "Cue speed: "
                                    << stroke.getLastImpactVelocity()
                                    << " m/s\n"
                                    << "Impulse: "
                                    << stroke.getLastImpulse()
                                    << " N.s\n"
                                    << "Ball speed: "
                                    << glm::length(cueBall->velocity)
                                    << " m/s\n"
                                    << "Angular speed: "
                                    << glm::length(
                                        cueBall->angularVelocity)
                                    << " rad/s\n"
                                    << "Contact X: "
                                    << currentPose.contact.x << '\n'
                                    << "Contact Y: "
                                    << currentPose.contact.y << '\n'
                                    << "-------------------\n";
                            }
                        }
                    }

                    // Move the cue and right hand only.
                    renderPose = stroke.apply(currentPose);
                }
            } else {
                aim.end();

                if (!shooting.isActive())
                    stroke.reset();
            }

            previousStrokeButton = strokeButton;
            previousShooting = poseActive;

            player.setShootingPose(
                renderPose,poseActive,dt);

            if (!shooting.isActive()) {
                glm::vec3 previous =
                    camera.getPosition();

                camera.update(handle,dt);

                camera.setPosition(
                    collision.resolve(
                        previous,camera.getPosition()));
            }

            int framebufferWidth;
            int framebufferHeight;

            glfwGetFramebufferSize(
                handle,&framebufferWidth,&framebufferHeight);

            if (framebufferWidth==0 ||
                framebufferHeight==0) {
                glfwWaitEventsTimeout(0.05);
                continue;
            }

            float aspect =
                static_cast<float>(framebufferWidth)/
                framebufferHeight;

            glm::mat4 view =
                camera.getViewMatrix();

            glm::mat4 projection =
                camera.getProjectionMatrix(aspect);

            glm::vec3 cameraPosition =
                camera.getPosition();

            player.update(handle,view,dt);

            glClearColor(0.035f,0.035f,0.04f,1.0f);
            glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

            shader.use();
            shader.setMat4("view",view);
            shader.setMat4("projection",projection);
            shader.setVec3("cameraPosition",cameraPosition);

            scene.draw();

            ballRenderer.draw(
                balls,view,projection,cameraPosition);

            player.draw(
                view,projection,cameraPosition);

            window.swapBuffers();

            ++frames;

            double elapsed =
                glfwGetTime()-fpsTimer;

            if (elapsed>=1.0) {
                double fps = frames/elapsed;
                int activeBalls = 0;

                for (const Ball& ball : balls) {
                    if (ball.active)
                        ++activeBalls;
                }

                std::ostringstream title;

                title
                    << "Billards | FPS: "
                    << static_cast<int>(fps)
                    << " | " << std::fixed
                    << std::setprecision(2)
                    << 1000.0/fps << " ms"
                    << " | VSync: "
                    << (vsync?"ON":"OFF")
                    << " | Balls: " << activeBalls
                    << " | Physics: 480 Hz"
                    << " | Cue: "
                    << (player.hasCue()?"YES":"NO")
                    << " | Chalk: "
                    << (player.hasChalk()?"YES":"NO")
                    << " | Stance: "
                    << shootingStateName(shooting.getState());

                if (poseActive) {
                    title << " | Pose: "
                        << (!currentPose.valid ? "INVALID" :
                            aimBlocked ? "BLOCKED" : "VALID");

                    if (currentPose.valid) {
                        title
                            << " | Mode: "
                            << (strokeButton?"STROKE":"AIM")
                            << " | Yaw: "
                            << currentPose.azimuth
                            << " deg"
                            << " | Elevation: "
                            << currentPose.elevation
                            << " deg"
                            << " | Contact X: "
                            << currentPose.contact.x
                            << " | Contact Y: "
                            << currentPose.contact.y
                            << " | Stroke: "
                            << stroke.getDisplacement()*100.0f
                            << " cm"
                            << " | Speed: "
                            << stroke.getVelocity()
                            << " m/s";
                    }
                }

                glfwSetWindowTitle(
                    handle,title.str().c_str());

                frames = 0;
                fpsTimer = glfwGetTime();
            }
        }

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Fatal error: "
            << e.what() << '\n';
        return 1;
    }
}