#pragma once

#include "MeshObject.hpp"

class Pyramid : public MeshObject {
public:
    Pyramid(float size = 1.0f);

    void update(float dt) override;
};
