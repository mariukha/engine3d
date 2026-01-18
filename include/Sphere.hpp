#pragma once

#include "MeshObject.hpp"

#ifdef __APPLE__
#include <OpenGL/glu.h>
#else
#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/glu.h>
#endif

class Sphere : public MeshObject {
public:
  Sphere(float radius = 1.0f, int sectors = 36, int stacks = 18);
  ~Sphere();

  void draw() override;
  void update(float dt) override;

private:
  float radius;
  int sectors;
  int stacks;
  GLUquadric *quadric = nullptr;
};
