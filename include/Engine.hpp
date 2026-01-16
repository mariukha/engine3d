#pragma once

#include "Camera.hpp"
#include "MeshObject.hpp"
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <memory>
#include <vector>

enum class ProjectionType { Perspective, Orthographic };

enum class ObjectType { Cube, Cylinder, Sphere, Pyramid, Point };

class Engine {
public:
  static Engine &instance();

  bool init(int width, int height, const char *title, bool fullscreen);
  void run();
  void shutdown();

  void setClearColor(float r, float g, float b);
  void toggleProjection();

  int getWidth() const;
  int getHeight() const;

  void handleMouseMove(double xpos, double ypos);
  void handleMouseClick(int button, int action);

  void spawnObject();

private:
  Engine() = default;

  static void framebufferSizeCallback(GLFWwindow *window, int width,
                                      int height);
  static void keyCallback(GLFWwindow *window, int key, int scancode, int action,
                          int mods);
  static void cursorPositionCallback(GLFWwindow *window, double xpos,
                                     double ypos);
  static void mouseButtonCallback(GLFWwindow *window, int button, int action,
                                  int mods);

  void updateProjection();
  void render();
  void update(float dt);

  GLFWwindow *window = nullptr;
  int windowWidth = 800;
  int windowHeight = 600;

  ProjectionType currentProj = ProjectionType::Perspective;

  float clearR = 0.2f;
  float clearG = 0.2f;
  float clearB = 0.2f;

  bool isMousePressed = false;
  double lastMouseX = 0.0;
  double lastMouseY = 0.0;
  float rotX = 0.0f;
  float rotY = 0.0f;

  Camera camera;
  bool firstMouse = true;

  bool isWarnModel = false;

  float lightPos[4] = {2.0f, 5.0f, 5.0f, 1.0f};
  float ambientColor[4] = {0.2f, 0.2f, 0.2f, 1.0f};
  float diffuseColor[4] = {0.8f, 0.8f, 0.8f, 1.0f};
  float specularColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};

  float spotDir[3] = {0.0f, -1.0f, 0.0f};
  float spotCutoff = 45.0f;
  float spotExponent = 5.0f;

  bool isSmoothShading = true;

  ObjectType currentObjectType = ObjectType::Cube;
  float currentColor[3] = {0.9f, 0.9f, 0.85f};
  bool textureEnabled = false;

  std::vector<std::unique_ptr<MeshObject>> objects;
  int selectedObjectIndex = -1;

  GLuint cubeTexture = 0;
  GLuint cylinderTexture = 0;
  GLuint pyramidTexture = 0;
  GLuint sphereTexture = 0;
};
