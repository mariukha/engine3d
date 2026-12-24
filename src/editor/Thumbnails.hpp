#pragma once

#include "render/Renderer.hpp"

#include <map>
#include <memory>
#include <string>

// Small pictures of the models for the editor. They are drawn one in each frame, so that a folder
// full of models does not hold up the start.
class Thumbnails {
public:
  static constexpr int SIZE = 128;

  explicit Thumbnails(Assets &assets) : assets(assets) {}

  // 0 while the picture is not ready.
  GLuint of(const std::string &model);
  // Draws one missing picture into the corner of the window, before anything else is drawn there.
  void update();

private:
  void draw(const std::string &model, GlTexture &picture);

  Assets &assets;
  std::map<std::string, GlTexture> pictures; // an empty one still has to be drawn
  std::unique_ptr<Renderer> renderer;        // only while there is something to draw
};
