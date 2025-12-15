#pragma once
#include "GameObject.hpp"

class Cube : public GameObject {
public:
    Cube(float size = 1.0f);
    void draw() override;
    void update(float dt) override;

private:
    float size;
};
