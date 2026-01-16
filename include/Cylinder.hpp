#pragma once

#include "MeshObject.hpp"

class Cylinder : public MeshObject {
public:
  Cylinder(float radius = 1.0f, float height = 2.0f, int sectors = 36);

  void update(float dt) override;

private:
  float radius;
  float height;

  void generateGeometry(int sectors);
};
