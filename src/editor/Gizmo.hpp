#pragma once

#include "core/Transform.hpp"
#include "render/Camera.hpp"

#include <imgui.h>

enum class Tool { Move, Rotate, Scale };

// Coloured handles around the selected object that can be dragged with the mouse.
class Gizmo {
public:
  struct View {
    const Camera &camera;
    glm::vec2 corner; // of the picture in the window, top left
    glm::vec2 size;
  };

  // Draws the handles and applies a drag. Returns true while the mouse is on or holding one.
  bool update(Tool tool, Transform &transform, const View &view, bool mouseAllowed, bool snap);
  bool isDragging() const { return dragged >= 0; }

private:
  int dragged = -1; // 0, 1, 2 for X, Y, Z and 3 for all together
  Transform start;
  float startValue = 0.0f;
  glm::vec2 startMouse{0.0f};
};
