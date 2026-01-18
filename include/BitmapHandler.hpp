#pragma once

#include <GLFW/glfw3.h>
#include <string>

class BitmapHandler {
public:
  static GLuint loadTexture(const std::string &filename);
};
