#define STB_IMAGE_IMPLEMENTATION
#include "BitmapHandler.hpp"
#include "stb_image.h"
#include <iostream>

#ifdef __APPLE__
#include <OpenGL/glu.h>
#else
#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/glu.h>
#endif

GLuint BitmapHandler::loadTexture(const std::string &filename) {
  int width;
  int height;
  int channels;

  unsigned char *data =
      stbi_load(filename.c_str(), &width, &height, &channels, 0);

  if (!data) {
    std::cerr << "Failed to load texture: " << filename << std::endl;
    return 0;
  }

  GLuint textureID;
  glGenTextures(1, &textureID);
  glBindTexture(GL_TEXTURE_2D, textureID);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                  GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

  GLenum format = (channels == 4) ? GL_RGBA : GL_RGB;

  gluBuild2DMipmaps(GL_TEXTURE_2D, format, width, height, format,
                    GL_UNSIGNED_BYTE, data);

  stbi_image_free(data);

  return textureID;
}
