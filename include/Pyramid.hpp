#pragma once
#include "GameObject.hpp"

class Pyramid : public GameObject {
public:
    Pyramid(float size = 1.0f);
    void draw() override;
private:
    float size;
};
