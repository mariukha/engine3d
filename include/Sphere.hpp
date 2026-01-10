#pragma once
<<<<<<< HEAD

#include "MeshObject.hpp"

class Sphere : public MeshObject {
public:
    Sphere(float radius = 1.0f, int sectors = 36, int stacks = 18);

    void update(float dt) override;

private:
    float radius;
=======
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
>>>>>>> c329567566609eff9753a8d4c5a73525e7521138

    void generateGeometry(int sectors, int stacks);
};
