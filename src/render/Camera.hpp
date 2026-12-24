#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

struct Camera {
  glm::vec3 position{0.0f, 2.0f, 8.0f};
  float yaw = 0.0f;   // degrees, 0 looks along -Z
  float pitch = 0.0f; // degrees, positive looks up
  float fieldOfView = 55.0f;
  float nearPlane = 0.1f;
  float farPlane = 400.0f;

  glm::vec3 forward() const {
    float y = glm::radians(yaw);
    float p = glm::radians(pitch);
    return {std::sin(y) * std::cos(p), std::sin(p), -std::cos(y) * std::cos(p)};
  }
  glm::vec3 right() const { return glm::normalize(glm::cross(forward(), glm::vec3(0, 1, 0))); }
  glm::vec3 up() const { return glm::cross(right(), forward()); }

  void lookAt(const glm::vec3 &target) {
    glm::vec3 direction = glm::normalize(target - position);
    pitch = glm::degrees(std::asin(glm::clamp(direction.y, -1.0f, 1.0f)));
    yaw = glm::degrees(std::atan2(direction.x, -direction.z));
  }

  glm::mat4 view() const { return glm::lookAt(position, position + forward(), glm::vec3(0, 1, 0)); }
  glm::mat4 projection(float aspect) const {
    return glm::perspective(glm::radians(fieldOfView), aspect, nearPlane, farPlane);
  }
  // Direction through a point of the picture, x and y from -1 to 1 with y up.
  glm::vec3 ray(const glm::vec2 &point, float aspect) const {
    float height = std::tan(glm::radians(fieldOfView) * 0.5f);
    return glm::normalize(forward() + right() * (point.x * height * aspect) + up() * (point.y * height));
  }
};
