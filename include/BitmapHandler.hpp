#pragma once
#include <string>
#include <GLFW/glfw3.h>

class BitmapHandler {
public:
    static GLuint loadTexture(const std::string& filename);
};
