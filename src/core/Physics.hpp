#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

using BodyId = std::uint32_t;

enum class ShapeType { Box, Sphere };

struct Shape {
  ShapeType type = ShapeType::Box;
  glm::vec3 halfSize{0.5f}; // Box
  float radius = 0.5f;      // Sphere
  glm::vec3 offset{0.0f};   // from the middle of the body
};

enum class BodyType {
  Static,    // never moves
  Kinematic, // moves with the velocity it is given, pushes others
  Dynamic,   // moved by forces and collisions
};

struct Body {
  BodyType type = BodyType::Dynamic;
  Shape shape;
  // A body made of several shapes, a boat with railings for example. They replace `shape`,
  // which then only says how heavy the body is to turn.
  std::vector<Shape> parts;
  glm::vec3 position{0.0f};
  glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
  glm::vec3 velocity{0.0f};
  glm::vec3 spin{0.0f}; // angular velocity in radians per second

  float mass = 1.0f;
  float friction = 0.6f;
  float bounce = 0.1f;
  float damping = 0.02f;    // share of velocity lost per second
  float spinDamping = 0.1f; // the same for spin
  bool sensor = false;      // reports contacts but does not stop anything

  bool asleep() const { return sleeping; }
  void wake() {
    sleeping = false;
    quietTime = 0.0f;
  }
  void applyImpulse(const glm::vec3 &impulse) {
    velocity += impulse * inverseMass;
    wake();
  }
  void applyForce(const glm::vec3 &value) {
    force += value;
    wake();
  }
  void applyForceAt(const glm::vec3 &value, const glm::vec3 &point) {
    applyForce(value);
    applyTorque(glm::cross(point - position, value));
  }
  glm::vec3 velocityAt(const glm::vec3 &point) const { return velocity + glm::cross(spin, point - position); }
  void applyTorque(const glm::vec3 &value) {
    torque += value;
    wake();
  }

private:
  friend class PhysicsWorld;

  float inverseMass = 0.0f;
  glm::vec3 inverseInertia{0.0f}; // around the body's own axes
  glm::mat3 inverseInertiaWorld{0.0f};
  glm::vec3 force{0.0f};
  glm::vec3 torque{0.0f};
  glm::vec3 startPosition{0.0f}; // at the beginning of the step
  glm::quat startRotation{1.0f, 0.0f, 0.0f, 0.0f};
  float quietTime = 0.0f;
  bool sleeping = false;
  bool used = false;
};

struct ContactPoint {
  glm::vec3 position{0.0f};
  float depth = 0.0f; // negative while the bodies are only close
};

// The normal points from the first body to the second.
struct Contact {
  glm::vec3 normal{0.0f, 1.0f, 0.0f};
  std::vector<ContactPoint> points;
};

struct PlacedShape {
  const Shape &shape;
  glm::vec3 position;
  glm::quat rotation;
};

// Returns nothing when the shapes are further apart than `margin`.
std::optional<Contact> collide(const PlacedShape &a, const PlacedShape &b, float margin);

struct RayHit {
  BodyId body = 0;
  float distance = 0.0f;
  glm::vec3 position{0.0f};
  glm::vec3 normal{0.0f};
};

class PhysicsWorld {
public:
  struct Touch {
    BodyId a = 0;
    BodyId b = 0;
    glm::vec3 normal{0.0f}; // from a to b
    glm::vec3 position{0.0f};
    float speed = 0.0f; // how fast they came together, only for new contacts
    bool isNew = false;
    bool sensor = false;
  };

  glm::vec3 gravity{0.0f, -9.81f, 0.0f};
  int substeps = 6;

  BodyId add(const Body &body);
  void remove(BodyId id);
  bool contains(BodyId id) const { return id < bodies.size() && bodies[id].used; }
  Body &body(BodyId id) { return bodies.at(id); }
  const Body &body(BodyId id) const { return bodies.at(id); }

  void step(float dt);

  // Everything that touched during the last step.
  const std::vector<Touch> &touches() const { return touchList; }

  std::optional<RayHit> raycast(const glm::vec3 &origin, const glm::vec3 &direction, float maxDistance,
                                BodyId ignore = ~0u) const;

private:
  struct SolverPoint {
    glm::vec3 position{0.0f};
    glm::vec3 fromA{0.0f};
    glm::vec3 fromB{0.0f};
    float depth = 0.0f;
    float approachSpeed = 0.0f; // before the step, negative when coming together
    float largestImpulse = 0.0f;
    float normalMass = 0.0f;
    float tangentMass[2] = {0.0f, 0.0f};
    // Impulses from the previous step are a good first guess for this one.
    float normalImpulse = 0.0f;
    float tangentImpulse[2] = {0.0f, 0.0f};
  };
  struct Key {
    BodyId a = 0;
    BodyId b = 0;
    std::uint32_t shapes = 0; // which shape of each body
    bool operator<(const Key &o) const { return a != o.a ? a < o.a : b != o.b ? b < o.b : shapes < o.shapes; }
  };
  struct Manifold {
    BodyId a = 0;
    BodyId b = 0;
    glm::vec3 normal{0.0f};
    glm::vec3 tangent[2];
    float friction = 0.0f;
    ShapeType shapeA = ShapeType::Box;
    ShapeType shapeB = ShapeType::Box;
    std::vector<SolverPoint> points;
    bool active = false;
  };
  using Pair = std::pair<BodyId, BodyId>;

  void findContacts();
  void updateManifold(const Key &key, const Contact &contact, ShapeType shapeA, ShapeType shapeB);
  void skipInnerEdges();
  void prepare(Manifold &manifold);
  void applyKnownImpulses(Manifold &manifold);
  void solve(Manifold &manifold, float dt, bool separate);
  void bounce(Manifold &manifold);
  void accelerate(float dt);
  void move(float dt);
  void updateSleep(float dt);
  void applyAt(Manifold &manifold, const SolverPoint &point, const glm::vec3 &impulse);
  static void updateInertia(Body &body);

  std::vector<Body> bodies;
  std::vector<BodyId> freeIds;
  std::map<Key, Manifold> manifolds;
  std::map<Pair, bool> sensorPairs; // true if touched in this step
  std::vector<Touch> touchList;
};
