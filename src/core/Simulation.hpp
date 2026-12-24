#pragma once

#include "core/ModelLoader.hpp"
#include "core/Scene.hpp"

#include <functional>
#include <unordered_map>

// Runs the physics of a scene and writes the results back into its objects.
class Simulation {
public:
  // What physics needs to know about a model.
  struct ModelShape {
    Bounds bounds;
    Collider collider;
  };
  using ShapeOf = std::function<ModelShape(const std::string &model)>;

  Simulation(Scene &scene, const ShapeOf &shapeOf);

  // An object created while the simulation runs.
  EntityId add(Entity entity);

  // Physics always moves in equal steps; `beforeStep` runs before each of them.
  void advance(float seconds, const std::function<void(float dt)> &beforeStep = {});

  PhysicsWorld &world() { return physics; }
  Body *bodyOf(EntityId id);
  float submerged(EntityId id) const; // part under water, from 0 to 1
  EntityId entityOf(BodyId id) const; // 0 if none

  void remove(EntityId id); // from the scene as well
  // Puts an object somewhere else at once, without speed.
  void teleport(EntityId id, const glm::vec3 &position);
  void teleport(EntityId id, const glm::vec3 &position, const glm::quat &rotation);

  struct Hit {
    EntityId a = 0;
    EntityId b = 0;
    glm::vec3 position{0.0f};
    float speed = 0.0f;
    bool sensor = false;
  };
  // New contacts since the last call.
  std::vector<Hit> takeHits();

  static constexpr float STEP = 1.0f / 120.0f;

private:
  struct Link {
    BodyId body = 0;
    glm::vec3 centerOffset{0.0f}; // from the origin of the model to the middle of the body
    glm::vec3 start{0.0f};        // where a mover begins
    glm::vec3 previousPosition{0.0f};
    glm::quat previousRotation{1.0f, 0.0f, 0.0f, 0.0f};
    float draft = 0.5f;
    float submerged = 0.0f;
  };

  void step();
  void applyWater();
  void writeBack(float fraction);

  void createBody(const Entity &entity);

  Scene &scene;
  ShapeOf shapeOf;
  PhysicsWorld physics;
  std::unordered_map<EntityId, Link> links;
  std::unordered_map<BodyId, EntityId> owners;
  std::unordered_map<EntityId, glm::vec3> moverStarts;
  std::vector<Hit> hits;
  float leftover = 0.0f;
  double time = 0.0;
};
