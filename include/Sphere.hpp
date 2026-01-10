#pragma once

#include "MeshObject.hpp"

class Sphere : public MeshObject {
public:
    Sphere(float radius = 1.0f, int sectors = 36, int stacks = 18);

    void update(float dt) override;

private:
    float radius;

    void generateGeometry(int sectors, int stacks);
};
