#pragma once

#include "MeshObject.hpp"

class Point : public MeshObject {
public:
  Point(float size = 10.0f);

  void update(float dt) override;
  void draw() override;

private:
  float pointSize;
};
