#pragma once

#include "DrawableObject.hpp"
#include "TransformableObject.hpp"
#include "UpdatableObject.hpp"

class GameObject : public UpdatableObject,
                   public DrawableObject,
                   public TransformableObject {
public:
  virtual ~GameObject() = default;
  virtual void update(float dt) override {}
  virtual void draw() override = 0;
};
