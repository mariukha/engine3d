#pragma once
<<<<<<< HEAD

#include "MeshObject.hpp"

class Pyramid : public MeshObject {
public:
    Pyramid(float size = 1.0f);

    void update(float dt) override;
=======
#include "GameObject.hpp"

class Pyramid : public GameObject {
public:
    Pyramid(float size = 1.0f);
    void draw() override;
private:
    float size;
>>>>>>> c329567566609eff9753a8d4c5a73525e7521138
};
