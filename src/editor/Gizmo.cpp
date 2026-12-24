#include "editor/Gizmo.hpp"

#include <glm/gtc/constants.hpp>

#include <array>
#include <cmath>
#include <limits>
#include <optional>

namespace {

const ImU32 COLORS[4] = {IM_COL32(226, 82, 74, 255), IM_COL32(120, 184, 72, 255), IM_COL32(74, 134, 232, 255),
                         IM_COL32(225, 225, 225, 255)};
const ImU32 ACTIVE = IM_COL32(255, 205, 70, 255);
constexpr float GRAB_DISTANCE = 9.0f;
constexpr int RING_POINTS = 48;

ImVec2 im(const glm::vec2 &v) {
  return {v.x, v.y};
}

std::optional<glm::vec2> project(const Gizmo::View &view, const glm::vec3 &point) {
  glm::mat4 matrix = view.camera.projection(view.size.x / view.size.y) * view.camera.view();
  glm::vec4 clip = matrix * glm::vec4(point, 1.0f);
  if (clip.w < 0.01f) {
    return std::nullopt;
  }
  glm::vec2 place = glm::vec2(clip) / clip.w;
  return view.corner + glm::vec2(place.x * 0.5f + 0.5f, 0.5f - place.y * 0.5f) * view.size;
}

float distanceToSegment(const glm::vec2 &p, const glm::vec2 &a, const glm::vec2 &b) {
  glm::vec2 ab = b - a;
  float length = glm::dot(ab, ab);
  float t = length > 0.0f ? glm::clamp(glm::dot(p - a, ab) / length, 0.0f, 1.0f) : 0.0f;
  return glm::distance(p, a + ab * t);
}

glm::vec3 mouseRay(const Gizmo::View &view, const glm::vec2 &mouse) {
  glm::vec2 place = (mouse - view.corner) / view.size;
  return view.camera.ray({place.x * 2.0f - 1.0f, 1.0f - place.y * 2.0f}, view.size.x / view.size.y);
}

// How far along the axis the mouse points.
float alongAxis(const glm::vec3 &origin, const glm::vec3 &axis, const glm::vec3 &eye, const glm::vec3 &ray) {
  glm::vec3 w = origin - eye;
  float b = glm::dot(axis, ray);
  float denominator = 1.0f - b * b;
  if (denominator < 1e-4f) {
    return 0.0f;
  }
  return (b * glm::dot(ray, w) - glm::dot(axis, w)) / denominator;
}

// The angle on a circle around the axis at which the mouse points.
float aroundAxis(const glm::vec3 &center, const glm::vec3 &axis, const glm::vec3 &u, const glm::vec3 &v,
                 const glm::vec3 &eye, const glm::vec3 &ray) {
  float facing = glm::dot(ray, axis);
  float distance = std::abs(facing) > 1e-3f ? glm::dot(center - eye, axis) / facing : 0.0f;
  glm::vec3 point = eye + ray * distance - center;
  return std::atan2(glm::dot(point, v), glm::dot(point, u));
}

float snapped(float value, float step) {
  return std::round(value / step) * step;
}

} // namespace

bool Gizmo::update(Tool tool, Transform &transform, const View &view, bool mouseAllowed, bool snap) {
  auto center = project(view, transform.position);
  if (!center) {
    dragged = -1;
    return false;
  }
  ImDrawList *draw = ImGui::GetBackgroundDrawList();
  draw->PushClipRect(im(view.corner), im(view.corner + view.size));
  glm::vec2 mouse(ImGui::GetIO().MousePos.x, ImGui::GetIO().MousePos.y);

  // The same size on the screen at any distance.
  float size = glm::distance(view.camera.position, transform.position) *
               std::tan(glm::radians(view.camera.fieldOfView) * 0.5f) * 0.26f;
  // Scaling only makes sense along the object's own axes.
  glm::mat3 axes = tool == Tool::Scale ? glm::mat3_cast(dragged >= 0 ? start.rotation : transform.rotation)
                                       : glm::mat3(1.0f);

  std::array<std::array<glm::vec2, RING_POINTS>, 3> rings;
  std::array<std::optional<glm::vec2>, 3> tips;
  int hovered = -1;
  float nearest = GRAB_DISTANCE;
  for (int axis = 0; axis < 3; ++axis) {
    float distance = std::numeric_limits<float>::max();
    if (tool == Tool::Rotate) {
      glm::vec3 u = axes[(axis + 1) % 3];
      glm::vec3 v = axes[(axis + 2) % 3];
      for (int i = 0; i < RING_POINTS; ++i) {
        float angle = glm::two_pi<float>() * i / RING_POINTS;
        rings[axis][i] =
            project(view, transform.position + (u * std::cos(angle) + v * std::sin(angle)) * size)
                .value_or(*center);
      }
      for (int i = 0; i < RING_POINTS; ++i) {
        distance =
            std::min(distance, distanceToSegment(mouse, rings[axis][i], rings[axis][(i + 1) % RING_POINTS]));
      }
    } else {
      tips[axis] = project(view, transform.position + axes[axis] * size);
      if (tips[axis]) {
        distance = distanceToSegment(mouse, glm::mix(*center, *tips[axis], 0.2f), *tips[axis]);
      }
    }
    if (distance < nearest) {
      nearest = distance;
      hovered = axis;
    }
  }
  if (tool == Tool::Scale && glm::distance(mouse, *center) < GRAB_DISTANCE) {
    hovered = 3;
  }
  if (!mouseAllowed) {
    hovered = -1;
  }

  const glm::vec3 &eye = view.camera.position;
  glm::vec3 ray = mouseRay(view, mouse);
  auto measure = [&](int axis) {
    if (axis == 3) {
      return 0.0f;
    }
    if (tool == Tool::Rotate) {
      return aroundAxis(start.position, axes[axis], axes[(axis + 1) % 3], axes[(axis + 2) % 3], eye, ray);
    }
    return alongAxis(start.position, axes[axis], eye, ray);
  };

  if (dragged < 0 && hovered >= 0 && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
    dragged = hovered;
    start = transform;
    startMouse = mouse;
    startValue = measure(dragged);
  }
  if (dragged >= 0 && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
    dragged = -1;
  }
  if (dragged >= 0) {
    float change = measure(dragged) - startValue;
    if (tool == Tool::Move) {
      glm::vec3 position = start.position + axes[dragged] * change;
      if (snap) {
        position[dragged] = snapped(position[dragged], 0.5f);
      }
      transform.position = position;
    } else if (tool == Tool::Rotate) {
      if (snap) {
        change = snapped(change, glm::radians(15.0f));
      }
      transform.rotation = glm::normalize(glm::angleAxis(change, axes[dragged]) * start.rotation);
    } else if (dragged == 3) {
      float factor = std::max(1.0f + (mouse.x - startMouse.x) * 0.01f, 0.05f);
      transform.scale = start.scale * (snap ? std::max(snapped(factor, 0.25f), 0.25f) : factor);
    } else {
      float reach = std::max(std::abs(startValue), size * 0.2f);
      float value = start.scale[dragged] * std::max(1.0f + change / reach, 0.02f);
      transform.scale[dragged] = snap ? std::max(snapped(value, 0.25f), 0.25f) : value;
    }
  }

  int active = dragged >= 0 ? dragged : hovered;
  for (int axis = 0; axis < 3; ++axis) {
    ImU32 color = active == axis || active == 3 ? ACTIVE : COLORS[axis];
    if (tool == Tool::Rotate) {
      std::array<ImVec2, RING_POINTS> points;
      for (int i = 0; i < RING_POINTS; ++i) {
        points[i] = im(rings[axis][i]);
      }
      draw->AddPolyline(points.data(), RING_POINTS, color, ImDrawFlags_Closed, 2.5f);
    } else if (tips[axis]) {
      draw->AddLine(im(*center), im(*tips[axis]), color, 3.0f);
      if (tool == Tool::Move) {
        glm::vec2 direction = *tips[axis] - *center;
        float length = glm::length(direction);
        if (length > 1.0f) {
          direction /= length;
          glm::vec2 side(-direction.y, direction.x);
          draw->AddTriangleFilled(im(*tips[axis] + direction * 13.0f), im(*tips[axis] + side * 6.0f),
                                  im(*tips[axis] - side * 6.0f), color);
        }
      } else {
        draw->AddRectFilled(im(*tips[axis] - 5.5f), im(*tips[axis] + 5.5f), color);
      }
    }
  }
  if (tool == Tool::Scale) {
    draw->AddRectFilled(im(*center - 6.0f), im(*center + 6.0f), active == 3 ? ACTIVE : COLORS[3]);
  }
  draw->PopClipRect();
  return active >= 0;
}
