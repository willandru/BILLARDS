#include "Window.hpp"
#include <stdexcept>

Window::Window(int, int, const char* title) {
    if (!glfwInit())
        throw std::runtime_error("Failed to initialize GLFW");

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = monitor ? glfwGetVideoMode(monitor) : nullptr;

    if (!mode) {
        glfwTerminate();
        throw std::runtime_error("Failed to detect primary monitor");
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_RED_BITS, mode->redBits);
    glfwWindowHint(GLFW_GREEN_BITS, mode->greenBits);
    glfwWindowHint(GLFW_BLUE_BITS, mode->blueBits);
    glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);

    handle = glfwCreateWindow(mode->width, mode->height, title, monitor, nullptr);

    if (!handle) {
        glfwTerminate();
        throw std::runtime_error("Failed to create fullscreen window");
    }

    glfwMakeContextCurrent(handle);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        glfwDestroyWindow(handle);
        glfwTerminate();
        throw std::runtime_error("Failed to initialize GLAD");
    }

    glfwSetFramebufferSizeCallback(handle, framebufferCallback);

    int width, height;
    glfwGetFramebufferSize(handle, &width, &height);
    glViewport(0, 0, width, height);

    glfwSetInputMode(handle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSwapInterval(1);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
}

Window::~Window() {
    if (handle) glfwDestroyWindow(handle);
    glfwTerminate();
}

bool Window::shouldClose() const {
    return glfwWindowShouldClose(handle);
}

void Window::swapBuffers() {
    glfwSwapBuffers(handle);
}

void Window::pollEvents() {
    glfwPollEvents();
}

float Window::getAspectRatio() const {
    int width, height;
    glfwGetFramebufferSize(handle, &width, &height);
    return height > 0 ? static_cast<float>(width) / height : 1.0f;
}

GLFWwindow* Window::getHandle() const {
    return handle;
}

void Window::framebufferCallback(GLFWwindow*, int width, int height) {
    glViewport(0, 0, width, height);
}