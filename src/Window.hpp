#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>

class Window
{
public:
    Window(int width, int height, const char* title);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool shouldClose() const;
    void swapBuffers();
    void pollEvents();

    float getAspectRatio() const;

    GLFWwindow* getHandle() const;

private:
    GLFWwindow* handle = nullptr;

    static void framebufferCallback(
        GLFWwindow* window,
        int width,
        int height
    );
};