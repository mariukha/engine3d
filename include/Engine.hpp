#pragma once

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <string>

enum class ProjectionType {
    Perspective,
    Orthographic
};

class Engine {
public:
    static Engine& instance();

    bool init(int width, int height, const char* title);
    void run(); 
    void shutdown();

    void setClearColor(float r, float g, float b);
    void toggleProjection(); 

    int getWidth() const { 
        return windowWidth; 
    }
    
    int getHeight() const { 
        return windowHeight; 
    }
    
    ProjectionType getProjectionType() const { 
        return currentProj; 
    }

private:
    Engine() = default;
    
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);

    void updateProjection();
    void render();
    void update(float dt);

    GLFWwindow* window = nullptr;
    int windowWidth = 800;
    int windowHeight = 600;
    
    ProjectionType currentProj = ProjectionType::Perspective;
    float clearR = 0.2f;
    float clearG = 0.2f;
    float clearB = 0.2f;
};
