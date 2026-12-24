#pragma once

#include <glad/gl.h>

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include <filesystem>
#include <set>
#include <string>

struct ImFont;

// A window with an OpenGL context, its input, and Dear ImGui for the interface.
class Window {
public:
  Window(const std::string &title, int width, int height);
  ~Window();
  Window(const Window &) = delete;
  Window &operator=(const Window &) = delete;

  bool isOpen() const { return !glfwWindowShouldClose(handle); }
  void close() { glfwSetWindowShouldClose(handle, GLFW_TRUE); }
  void keepOpen() { glfwSetWindowShouldClose(handle, GLFW_FALSE); }
  void setTitle(const std::string &title) { glfwSetWindowTitle(handle, title.c_str()); }

  // For the project's own lettering. Call it before the first beginFrame().
  ImFont *addFont(const std::filesystem::path &file, float size);

  // Everything between begin and end is one picture. Returns the time since the last one.
  float beginFrame();
  void drawInterface(); // everything made with ImGui since beginFrame
  void endFrame();

  glm::ivec2 pixels() const; // larger than size() on high-density screens
  glm::ivec2 size() const;

  bool isDown(int key) const { return glfwGetKey(handle, key) == GLFW_PRESS; }
  bool wasPressed(int key) const { return pressed.count(key) > 0; }
  bool isMouseDown(int button) const { return glfwGetMouseButton(handle, button) == GLFW_PRESS; }
  glm::vec2 mouseMove() const { return mouseDelta; }
  float scroll() const { return scrollDelta; }
  void captureMouse(bool capture); // hides the cursor and keeps it in the window

private:
  GLFWwindow *handle = nullptr;
  float pixelRatio = 1.0f;
  std::set<int> pressed;
  glm::vec2 mousePosition{0.0f};
  glm::vec2 mouseDelta{0.0f};
  float scrollDelta = 0.0f;
  float scrollTotal = 0.0f;
  std::set<int> pressedNext;
  bool captured = false;
  bool skipMouse = true;
  double lastTime = 0.0;
};
