#include "render/Window.hpp"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <stdexcept>
#include <utility>

Window::Window(const std::string &title, int width, int height) {
  if (!glfwInit()) {
    throw std::runtime_error("Cannot start GLFW");
  }
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
  handle = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
  if (!handle) {
    glfwTerminate();
    throw std::runtime_error("Cannot open a window with OpenGL 3.3");
  }
  glfwMakeContextCurrent(handle);
  if (!gladLoadGL(glfwGetProcAddress)) {
    glfwDestroyWindow(handle);
    glfwTerminate();
    throw std::runtime_error("Cannot load OpenGL");
  }
  glfwSwapInterval(1);

  glfwSetWindowUserPointer(handle, this);
  glfwSetKeyCallback(handle, [](GLFWwindow *window, int key, int, int action, int) {
    if (action == GLFW_PRESS) {
      static_cast<Window *>(glfwGetWindowUserPointer(window))->pressedNext.insert(key);
    }
  });
  glfwSetScrollCallback(handle, [](GLFWwindow *window, double, double y) {
    static_cast<Window *>(glfwGetWindowUserPointer(window))->scrollTotal += static_cast<float>(y);
  });

  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.IniFilename = nullptr;
  std::string font = (std::filesystem::path(ENGINE_ASSETS_DIR) / "fonts" / "Karla-Regular.ttf").string();
  int windowWidth = 0, framebufferWidth = 0;
  glfwGetWindowSize(handle, &windowWidth, nullptr);
  glfwGetFramebufferSize(handle, &framebufferWidth, nullptr);
  pixelRatio = windowWidth > 0 ? static_cast<float>(framebufferWidth) / windowWidth : 1.0f;
  // Fonts are drawn at the density of the screen and shown at the same size everywhere.
  for (float size : {17.0f, 30.0f, 64.0f}) {
    io.Fonts->AddFontFromFileTTF(font.c_str(), size * pixelRatio);
  }
  io.FontGlobalScale = 1.0f / pixelRatio;
  // ImGui adds its own callbacks and still calls ours.
  ImGui_ImplGlfw_InitForOpenGL(handle, true);
  ImGui_ImplOpenGL3_Init("#version 330 core");
  lastTime = glfwGetTime();
}

Window::~Window() {
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
  glfwDestroyWindow(handle);
  glfwTerminate();
}

ImFont *Window::addFont(const std::filesystem::path &file, float size) {
  if (!std::filesystem::exists(file)) {
    throw std::runtime_error("There is no font " + file.string());
  }
  return ImGui::GetIO().Fonts->AddFontFromFileTTF(file.string().c_str(), size * pixelRatio);
}

float Window::beginFrame() {
  glfwPollEvents();
  pressed = std::exchange(pressedNext, {});
  scrollDelta = std::exchange(scrollTotal, 0.0f);

  double x = 0.0, y = 0.0;
  glfwGetCursorPos(handle, &x, &y);
  glm::vec2 position(static_cast<float>(x), static_cast<float>(y));
  // The cursor jumps when it is captured or released, and that is not a movement.
  mouseDelta = skipMouse ? glm::vec2(0.0f) : position - mousePosition;
  skipMouse = false;
  mousePosition = position;

  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();

  double now = glfwGetTime();
  auto passed = static_cast<float>(now - lastTime);
  lastTime = now;
  return passed;
}

void Window::drawInterface() {
  ImGui::Render();
  glm::ivec2 area = pixels();
  glViewport(0, 0, area.x, area.y);
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void Window::endFrame() {
  glfwSwapBuffers(handle);
}

glm::ivec2 Window::pixels() const {
  glm::ivec2 result(0);
  glfwGetFramebufferSize(handle, &result.x, &result.y);
  return result;
}

glm::ivec2 Window::size() const {
  glm::ivec2 result(0);
  glfwGetWindowSize(handle, &result.x, &result.y);
  return result;
}

void Window::captureMouse(bool capture) {
  if (capture == captured) {
    return;
  }
  captured = capture;
  skipMouse = true;
  glfwSetInputMode(handle, GLFW_CURSOR, capture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}
