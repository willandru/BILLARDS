#include "Window.hpp"

#include <stdexcept>

Window::Window(
    int width,
    int height,
    const char* title
)
{
    if (!glfwInit())
    {
        throw std::runtime_error(
            "Failed to initialize GLFW"
        );
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );

    glfwWindowHint(GLFW_SAMPLES, 4);

    handle = glfwCreateWindow(
        width,
        height,
        title,
        nullptr,
        nullptr
    );

    if (!handle)
    {
        glfwTerminate();

        throw std::runtime_error(
            "Failed to create window"
        );
    }

    glfwMakeContextCurrent(handle);

    if (!gladLoadGLLoader(
        reinterpret_cast<GLADloadproc>(
            glfwGetProcAddress
        )))
    {
        glfwDestroyWindow(handle);
        glfwTerminate();

        throw std::runtime_error(
            "Failed to initialize GLAD"
        );
    }

    glfwSetFramebufferSizeCallback(
        handle,
        framebufferCallback
    );

    int framebufferWidth;
    int framebufferHeight;

    glfwGetFramebufferSize(
        handle,
        &framebufferWidth,
        &framebufferHeight
    );

    glViewport(
        0,
        0,
        framebufferWidth,
        framebufferHeight
    );

    glfwSetInputMode(
        handle,
        GLFW_CURSOR,
        GLFW_CURSOR_DISABLED
    );

    glfwSwapInterval(1);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
}

Window::~Window()
{
    if (handle)
        glfwDestroyWindow(handle);

    glfwTerminate();
}

bool Window::shouldClose() const
{
    return glfwWindowShouldClose(handle);
}

void Window::swapBuffers()
{
    glfwSwapBuffers(handle);
}

void Window::pollEvents()
{
    glfwPollEvents();
}

float Window::getAspectRatio() const
{
    int width;
    int height;

    glfwGetFramebufferSize(
        handle,
        &width,
        &height
    );

    if (height == 0)
        return 1.0f;

    return static_cast<float>(width) /
           static_cast<float>(height);
}

GLFWwindow* Window::getHandle() const
{
    return handle;
}

void Window::framebufferCallback(
    GLFWwindow* window,
    int width,
    int height
)
{
    glViewport(0, 0, width, height);
}