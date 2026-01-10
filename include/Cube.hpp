#pragma once

#include "MeshObject.hpp"

class Cube : public MeshObject {
public:
    Cube(float size = 1.0f);

    void update(float dt) override;
};
