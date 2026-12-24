#include "editor/Thumbnails.hpp"

#include <cmath>

GLuint Thumbnails::of(const std::string &model) {
  return pictures[model];
}

void Thumbnails::update() {
  for (auto &[model, picture] : pictures) {
    if (!picture) {
      draw(model, picture);
      return;
    }
  }
  renderer.reset();
}

void Thumbnails::draw(const std::string &model, GlTexture &picture) {
  if (!renderer) {
    renderer = std::make_unique<Renderer>(assets);
  }
  // Like in a photo studio: one grey all around and light from the side.
  Scene studio;
  Environment &light = studio.environment;
  light.skyColor = glm::vec3(0.4f);
  light.horizonColor = light.groundColor = glm::vec3(0.45f);
  light.sunDirection = {-0.6f, -1.0f, -0.5f};
  light.ambient = 1.0f;
  light.clouds = 0.0f;
  light.fog = 0.0f;
  light.wind = 0.0f;
  Entity entity;
  entity.model = model;
  studio.add(entity);

  const Bounds &bounds = assets.model(model).bounds;
  float radius = glm::length(bounds.halfSize());
  Camera camera;
  camera.fieldOfView = 26.0f;
  camera.yaw = -32.0f;
  camera.pitch = -22.0f;
  float distance = radius / std::sin(glm::radians(camera.fieldOfView) * 0.5f) * 0.92f;
  camera.position = bounds.center() - camera.forward() * distance;
  camera.nearPlane = distance * 0.05f;
  camera.farPlane = distance * 4.0f;
  renderer->draw(studio, camera, {0, 0}, {SIZE, SIZE});

  picture = generate<GlTexture>(glGenTextures);
  glBindTexture(GL_TEXTURE_2D, picture);
  glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
  glReadBuffer(GL_BACK);
  glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 0, 0, SIZE, SIZE, 0);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}
