#pragma once

#include "MeshObject.hpp"

class Point : public MeshObject {
public:
  Point(float size = 5.0f);

  void draw() override;
  void update(float dt) override;

private:
  float pointSize;
};
