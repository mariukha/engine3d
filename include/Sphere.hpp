#pragma once
#include "GameObject.hpp"
#include <vector>

class Sphere : public GameObject {
public:
    Sphere(float radius = 1.0f, int sectors = 36, int stacks = 18);
    void draw() override;

private:
    float radius;
    std::vector<float> vertices;
    std::vector<float> normals;
    std::vector<unsigned int> indices;

    void generateGeometry(int sectors, int stacks);
};
