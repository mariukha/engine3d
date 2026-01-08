#pragma once

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include "Camera.hpp"

enum class ProjectionType {
    Perspective,
    Orthographic
};

class Engine {
public:
    static Engine& instance();

    bool init(int width, int height, const char* title, bool fullscreen);
    void run();
    void shutdown();

    void setClearColor(float r, float g, float b);
    void toggleProjection();

    int getWidth() const { return windowWidth; }
    int getHeight() const { return windowHeight; }

    void handleMouseMove(double xpos, double ypos);
    void handleMouseClick(int button, int action);

private:
    Engine() = default;

    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void cursorPositionCallback(GLFWwindow* window, double xpos, double ypos);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);

    void updateProjection();
    void render();
    void update(float dt);

    GLFWwindow* window = nullptr;
    int windowWidth = 800;
    int windowHeight = 600;

    ProjectionType currentProj = ProjectionType::Perspective;
    float clearR = 0.2f, clearG = 0.2f, clearB = 0.2f;

    bool isMousePressed = false;
    double lastMouseX = 0.0;
    double lastMouseY = 0.0;
    float rotX = 0.0f;
    float rotY = 0.0f;

    Camera camera;
    bool firstMouse = true;
    bool isSmoothShading = true;
};
