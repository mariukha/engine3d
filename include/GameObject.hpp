#pragma once

#include "UpdatableObject.hpp"
#include "DrawableObject.hpp"
#include "TransformableObject.hpp"

class GameObject : public UpdatableObject, public DrawableObject, public TransformableObject {
public:
    virtual ~GameObject() = default;

    virtual void update(float dt) override {}
    virtual void draw() override = 0;
};
