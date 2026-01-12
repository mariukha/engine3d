#include "Engine.hpp"
#include "ShapeRenderer.hpp"
#include "Cube.hpp"
#include "Pyramid.hpp"
#include "Sphere.hpp"
#include "BitmapHandler.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

static Cube testCube(2.0f);
static Pyramid testPyramid(1.5f);
static Sphere testSphere(1.5f, 36, 18);

Engine& Engine::instance() {
    static Engine engine;
    return engine;
}

int Engine::getWidth() const {
    return windowWidth;
}

int Engine::getHeight() const {
    return windowHeight;
}

bool Engine::init(int width, int height, const char* title, bool fullscreen) {
    windowWidth = width;
    windowHeight = height;

    if (!glfwInit()) {
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

    GLFWmonitor* monitor = fullscreen ? glfwGetPrimaryMonitor() : nullptr;
    window = glfwCreateWindow(width, height, title, monitor, nullptr);

    if (!window) {
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetCursorPosCallback(window, cursorPositionCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);

    updateProjection();

    GLuint cubeTex = BitmapHandler::loadTexture("assets/cube.png");
    testCube.setTexture(cubeTex);

    GLuint pyramidTex = BitmapHandler::loadTexture("assets/pyramid.png");
    testPyramid.setTexture(pyramidTex);

    GLuint sphereTex = BitmapHandler::loadTexture("assets/sphere.png");
    testSphere.setTexture(sphereTex);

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
    } else {
        currentProj = ProjectionType::Perspective;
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

    float aspect = static_cast<float>(w) / static_cast<float>(h);
    glm::mat4 projection;

    if (currentProj == ProjectionType::Perspective) {
        projection = glm::perspective(glm::radians(60.0f), aspect, 0.1f, 100.0f);
    } else {
        float scale = 6.0f;
        projection = glm::ortho(-scale * aspect, scale * aspect, -scale, scale, 0.1f, 100.0f);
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

        update(static_cast<float>(deltaTime));
        render();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    shutdown();
}

void Engine::render() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    glm::mat4 view = camera.getViewMatrix();
    glMultMatrixf(glm::value_ptr(view));

    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambientColor);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseColor);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specularColor);

    if (isWarnModel) {
        glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, spotDir);
        glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, spotCutoff);
        glLightf(GL_LIGHT0, GL_SPOT_EXPONENT, spotExponent);
    } else {
        glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, 180.0f);
    }

    ShapeRenderer::drawAxes(20.0f);

    testCube.draw();

    testSphere.position = glm::vec3(5.0f, 0.0f, -5.0f);
    testSphere.draw();

    testPyramid.position = glm::vec3(-5.0f, -3.0f, 0.0f);
    testPyramid.draw();
}

void Engine::update(float dt) {
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        camera.processKeyboard(0, dt);
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        camera.processKeyboard(1, dt);
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        camera.processKeyboard(2, dt);
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        camera.processKeyboard(3, dt);
    }

    float moveSpeed = 5.0f * dt;
    float rotSpeed = 90.0f * dt;
    float scaleSpeed = 1.0f * dt;

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) {
        testCube.position.y += moveSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
        testCube.position.y -= moveSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
        testCube.position.x += moveSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) {
        testCube.position.x -= moveSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS) {
        testCube.position.z -= moveSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_BACKSLASH) == GLFW_PRESS) {
        testCube.position.z += moveSpeed;
    }

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
        testCube.rotation.x += rotSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) {
        testCube.rotation.x -= rotSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS) {
        testCube.rotation.y += rotSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS) {
        testCube.rotation.y -= rotSpeed;
    }

    if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS) {
        testCube.scale += glm::vec3(scaleSpeed);
    }
    if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS) {
        testCube.scale -= glm::vec3(scaleSpeed);
        if (testCube.scale.x < 0.1f) {
            testCube.scale = glm::vec3(0.1f);
        }
    }
}

void Engine::shutdown() {
    glfwDestroyWindow(window);
    glfwTerminate();
}

void Engine::handleMouseMove(double xpos, double ypos) {
    if (firstMouse) {
        lastMouseX = xpos;
        lastMouseY = ypos;
        firstMouse = false;
    }

    float xoffset = static_cast<float>(xpos - lastMouseX);
    float yoffset = static_cast<float>(lastMouseY - ypos);

    lastMouseX = xpos;
    lastMouseY = ypos;

    camera.processMouseMovement(xoffset, yoffset);
}

void Engine::handleMouseClick(int button, int action) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            isMousePressed = true;
        } else if (action == GLFW_RELEASE) {
            isMousePressed = false;
        }
    }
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
        if (key == GLFW_KEY_K) {
            instance().isWarnModel = !instance().isWarnModel;
        }
        if (key == GLFW_KEY_L) {
            instance().isSmoothShading = !instance().isSmoothShading;
            glShadeModel(instance().isSmoothShading ? GL_SMOOTH : GL_FLAT);
        }
    }
}

void Engine::cursorPositionCallback(GLFWwindow* window, double xpos, double ypos) {
    instance().handleMouseMove(xpos, ypos);
}

void Engine::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    instance().handleMouseClick(button, action);
}
