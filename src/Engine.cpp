#include "Engine.hpp"
#include "ShapeRenderer.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

Engine& Engine::instance() {
    static Engine engine;
    return engine;
}

bool Engine::init(int width, int height, const char* title) {
    windowWidth = width;
    windowHeight = height;

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

    window = glfwCreateWindow(width, height, title, nullptr, nullptr);
    
    if (!window) {
        std::cerr << "Failed to create window" << std::endl;
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetKeyCallback(window, keyCallback);

    glEnable(GL_DEPTH_TEST);

    std::cout << "Engine initialized (GLFW). Controls:" << std::endl;
    std::cout << " [P] - Toggle Projection" << std::endl;
    std::cout << " [ESC] - Exit" << std::endl;
              
    updateProjection();
    
    return true;
}

void Engine::setClearColor(float r, float g, float b) {
    clearR = r;
    clearG = g;
    clearB = b;
    glClearColor(clearR, clearG, clearB, 1.0f);
}

void Engine::toggleProjection() {
    if (currentProj == ProjectionType::Perspective) {
        currentProj = ProjectionType::Orthographic;
        std::cout << "Projection: Orthographic" << std::endl;
    } 
    else {
        currentProj = ProjectionType::Perspective;
        std::cout << "Projection: Perspective" << std::endl;
    }
    updateProjection();
}

void Engine::updateProjection() {
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);
    
    if (h == 0) {
        h = 1;
    }
    
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    float aspect = (float)w / (float)h;
    glm::mat4 projection;

    if (currentProj == ProjectionType::Perspective) {
        projection = glm::perspective(glm::radians(60.0f), aspect, 0.1f, 100.0f);
    } 
    else {
        float scale = 5.0f;
        projection = glm::ortho(
            -scale * aspect, 
            scale * aspect, 
            -scale, 
            scale, 
            0.1f, 
            100.0f
        );
    }

    glLoadMatrixf(glm::value_ptr(projection));
    glMatrixMode(GL_MODELVIEW);
}

void Engine::run() {
    double lastTime = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        double currentTime = glfwGetTime();
        double deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        update(deltaTime);
        render();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    
    shutdown();
}

void Engine::render() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    glTranslatef(0.0f, 0.0f, -15.0f);
    
    static float angle = 0.0f;
    angle += 0.5f;
    glRotatef(angle, 0.5f, 1.0f, 0.0f);

    ShapeRenderer::drawAxes(10.0f);

    glColor3f(1.0f, 0.5f, 0.2f);
    ShapeRenderer::drawCube(2.0f);
}

void Engine::update(float dt) {
}

void Engine::shutdown() {
    glfwDestroyWindow(window);
    glfwTerminate();
}

void Engine::framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
    instance().windowWidth = width;
    instance().windowHeight = height;
    instance().updateProjection();
}

void Engine::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        if (key == GLFW_KEY_ESCAPE) {
            glfwSetWindowShouldClose(window, true);
        }
        
        if (key == GLFW_KEY_P) {
            instance().toggleProjection();
        }
    }
}
