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

int main() {
    try {
        constexpr float roomWidth = 10.0f;
        constexpr float roomLength = 8.0f;
        constexpr float roomHeight = 3.0f;

        Window window(1280,720,"Billards");
        Camera camera;
        Shader shader(vertexShaderSource,fragmentShaderSource);

        const glm::vec3 caromPosition(-2.5f,0,0);
        const glm::vec3 poolPosition(2.5f,0,0);

        const TableConfig caromConfig = TableConfig::threeCushion();
        const TableConfig poolConfig = TableConfig::eightBall();

        Room room(roomWidth,roomLength,roomHeight);
        Table carom(caromPosition,caromConfig);
        Table pool(poolPosition,poolConfig);

        CueRack rack({0.0f,0.35f,-roomLength*0.5f+0.005f});

        Collision collision(roomWidth,roomLength,0.25f);
        collision.addObstacle(carom.getCenter(),carom.getOuterSize());
        collision.addObstacle(pool.getCenter(),pool.getOuterSize());

        MeshData data;
        room.build(data);
        carom.build(data);
        pool.build(data);
        rack.build(data);

        Mesh scene(data);

        std::vector<Ball> balls =
            BallFactory::threeCushion(caromPosition,caromConfig.height);

        std::vector<Ball> poolBalls =
            BallFactory::eightBall(poolPosition,poolConfig.height);

        balls.insert(balls.end(),poolBalls.begin(),poolBalls.end());

        BallRenderer ballRenderer;

        std::vector<ChalkSurface> surfaces =
            ChalkPlacement::createSurfaces(caromPosition,caromConfig);

        std::vector<ChalkSurface> poolSurfaces =
            ChalkPlacement::createSurfaces(poolPosition,poolConfig);

        surfaces.insert(surfaces.end(),
            poolSurfaces.begin(),poolSurfaces.end());

        Player player(
            rack.createCues(),
            Chalk::create(
                caromPosition,caromConfig.height,
                poolPosition,poolConfig.height),
            std::move(surfaces));

        std::cout << "Billards initialized successfully\n"
                  << "OpenGL: " << glGetString(GL_VERSION) << '\n'
                  << "Static vertices: " << data.vertices.size() << '\n'
                  << "Static triangles: " << data.indices.size()/3 << '\n'
                  << "Billiard balls: " << balls.size() << '\n'
                  << "Cues: 6\n"
                  << "Chalks: 3\n"
                  << "Interaction: F\n";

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

        glfwSwapInterval(1);

        double lastTime = glfwGetTime();
        double fpsTimer = lastTime;
        int frames = 0;

        while (!window.shouldClose()) {
            double now = glfwGetTime();

            float dt = std::clamp(
                static_cast<float>(now-lastTime),0.0f,0.10f);

            lastTime = now;
            window.pollEvents();

            if (glfwGetKey(handle,GLFW_KEY_ESCAPE)==GLFW_PRESS)
                glfwSetWindowShouldClose(handle,GLFW_TRUE);

            bool currentV =
                glfwGetKey(handle,GLFW_KEY_V)==GLFW_PRESS;

            if (currentV && !previousV) {
                vsync = !vsync;
                glfwSwapInterval(vsync ? 1 : 0);
            }

            previousV = currentV;

            glm::vec3 previous = camera.getPosition();

            camera.update(handle,dt);

            camera.setPosition(
                collision.resolve(previous,camera.getPosition()));

            int framebufferWidth,framebufferHeight;

            glfwGetFramebufferSize(handle,
                &framebufferWidth,&framebufferHeight);

            if (framebufferWidth==0 || framebufferHeight==0) {
                glfwWaitEventsTimeout(0.05);
                continue;
            }

            float aspect =
                static_cast<float>(framebufferWidth)/framebufferHeight;

            glm::mat4 view = camera.getViewMatrix();
            glm::mat4 projection = camera.getProjectionMatrix(aspect);
            glm::vec3 cameraPosition = camera.getPosition();

            player.update(handle,view,dt);

            glClearColor(0.035f,0.035f,0.04f,1.0f);
            glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

            shader.use();
            shader.setMat4("view",view);
            shader.setMat4("projection",projection);
            shader.setVec3("cameraPosition",cameraPosition);

            scene.draw();

            ballRenderer.draw(balls,view,projection,cameraPosition);

            player.draw(view,projection,cameraPosition);

            window.swapBuffers();
            ++frames;

            double elapsed = glfwGetTime()-fpsTimer;

            if (elapsed>=1.0) {
                double fps = frames/elapsed;

                std::ostringstream title;

                title << "Billards | FPS: " << static_cast<int>(fps)
                      << " | " << std::fixed << std::setprecision(2)
                      << 1000.0/fps << " ms"
                      << " | VSync: " << (vsync?"ON":"OFF")
                      << " | Cue: " << (player.hasCue()?"YES":"NO")
                      << " | Chalk: " << (player.hasChalk()?"YES":"NO");

                glfwSetWindowTitle(handle,title.str().c_str());

                frames = 0;
                fpsTimer = glfwGetTime();
            }
        }

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << '\n';
        return 1;
    }
}