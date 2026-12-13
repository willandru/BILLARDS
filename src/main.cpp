#include "Window.hpp"
#include "Camera.hpp"
#include "Shader.hpp"
#include "Grid.hpp"

#include <glm/glm.hpp>

#include <algorithm>
#include <iostream>
#include <exception>
#include <string>

const char* vertexShaderSource = R"(
    #version 330 core

    layout (location = 0) in vec3 aPosition;
    layout (location = 1) in vec3 aColor;

    out vec3 vertexColor;

    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;

    void main()
    {
        vertexColor = aColor;

        gl_Position =
            projection
            * view
            * model
            * vec4(aPosition, 1.0);
    }
)";

const char* fragmentShaderSource = R"(
    #version 330 core

    in vec3 vertexColor;

    out vec4 FragColor;

    void main()
    {
        FragColor = vec4(vertexColor, 1.0);
    }
)";

int main()
{
    try
    {
        // Initialize application
        Window window(
            1280,
            720,
            "Billards"
        );

        Camera camera;

        Shader shader(
            vertexShaderSource,
            fragmentShaderSource
        );

        Grid grid(
            10,     // Half-size
            1.0f    // Spacing in meters
        );

        double lastTime = glfwGetTime();

        double fpsTimer = lastTime;
        int frameCount = 0;

        std::cout
            << "Billards initialized successfully\n";

        std::cout
            << "OpenGL: "
            << glGetString(GL_VERSION)
            << '\n';

        // Main game loop
        while (!window.shouldClose())
        {
            double currentTime = glfwGetTime();

            float deltaTime =
                static_cast<float>(
                    currentTime - lastTime
                );

            lastTime = currentTime;

            deltaTime = std::clamp(
                deltaTime,
                0.0f,
                0.05f
            );

            window.pollEvents();

            GLFWwindow* handle =
                window.getHandle();

            // Exit
            if (
                glfwGetKey(
                    handle,
                    GLFW_KEY_ESCAPE
                ) == GLFW_PRESS
            )
            {
                glfwSetWindowShouldClose(
                    handle,
                    GLFW_TRUE
                );
            }

            // Update player
            camera.update(
                handle,
                deltaTime
            );

            // Clear framebuffer
            glClearColor(
                0.08f,
                0.09f,
                0.11f,
                1.0f
            );

            glClear(
                GL_COLOR_BUFFER_BIT
                | GL_DEPTH_BUFFER_BIT
            );

            // Camera transformations
            glm::mat4 model(1.0f);

            glm::mat4 view =
                camera.getViewMatrix();

            glm::mat4 projection =
                camera.getProjectionMatrix(
                    window.getAspectRatio()
                );

            // Render scene
            shader.use();

            shader.setMat4("model", model);
            shader.setMat4("view", view);
            shader.setMat4(
                "projection",
                projection
            );

            grid.draw();

            window.swapBuffers();

            // FPS counter
            ++frameCount;

            double elapsed =
                currentTime - fpsTimer;

            if (elapsed >= 1.0)
            {
                int fps = static_cast<int>(
                    frameCount / elapsed
                );

                glm::vec3 position =
                    camera.getPosition();

                std::string title =
                    "Billards | FPS: "
                    + std::to_string(fps)
                    + " | Height: "
                    + std::to_string(position.y)
                    + " m";

                glfwSetWindowTitle(
                    handle,
                    title.c_str()
                );

                frameCount = 0;
                fpsTimer = currentTime;
            }
        }

        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr
            << "Fatal error: "
            << error.what()
            << '\n';

        return 1;
    }
}