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

class Cylinder : public MeshObject {
public:
  Cylinder(float radius = 1.0f, float height = 2.0f, int sectors = 36);
  ~Cylinder();

  void draw() override;
  void update(float dt) override;

private:
  float radius;
  float height;
  int sectors;
  GLUquadric *quadric = nullptr;
};
