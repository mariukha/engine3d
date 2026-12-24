#pragma once

#include "core/Physics.hpp"
#include "core/Transform.hpp"
#include "core/Water.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

// A scene is a list of objects. What an object does depends on which optional parts it has.

using EntityId = std::uint32_t;

// Changes the look of a model without touching its file.
struct MaterialSettings {
  glm::vec3 color{1.0f}; // multiplies the colour of the model
  float roughness = 0.8f;
  float metallic = 0.0f;
  glm::vec3 emission{0.0f};
  std::string texture; // file in assets/textures, empty for none
  float tiling = 0.0f; // texture repeats per metre, 0 uses the coordinates of the model
};

struct PhysicsSettings {
  BodyType type = BodyType::Static;
  ShapeType shape = ShapeType::Box;
  float mass = 1.0f;
  float friction = 0.6f;
  float bounce = 0.1f;
  bool sensor = false;
  float draft = 0.5f; // how much of it is under water when it floats, 1 or more sinks
};

struct LightSettings {
  glm::vec3 color{1.0f, 0.85f, 0.6f};
  float intensity = 10.0f;
  float range = 10.0f;
};

// Moves the object there and back again.
struct MoverSettings {
  glm::vec3 offset{0.0f, 2.0f, 0.0f};
  float seconds = 4.0f; // for the whole round
};

struct Entity {
  EntityId id = 0;
  std::string name;
  std::string tag; // free text for the game: "coin", "goal"...
  Transform transform;
  std::string model; // "cube" and other shapes, or a file in assets/models; empty for none
  std::optional<MaterialSettings> material;
  std::optional<PhysicsSettings> physics;
  std::optional<LightSettings> light;
  std::optional<MoverSettings> mover;
  glm::vec3 turning{0.0f}; // degrees per second, for objects that spin for show
};

struct Environment {
  glm::vec3 sunDirection{-0.5f, -1.0f, -0.35f}; // the way the light goes
  glm::vec3 sunColor{1.0f, 0.95f, 0.85f};
  float sunIntensity = 3.2f;
  glm::vec3 skyColor{0.24f, 0.45f, 0.78f};
  glm::vec3 horizonColor{0.72f, 0.82f, 0.9f};
  glm::vec3 groundColor{0.55f, 0.64f, 0.68f};
  float ambient = 1.0f;
  float fog = 0.004f;
  float exposure = 1.0f;
  float clouds = 0.35f; // share of the sky, 0 to 1
  float wind = 0.5f;    // moves leaves and grass
  std::optional<WaterSettings> water;
};

class Scene {
public:
  Environment environment;

  // Not saved:
  float time = 0.0f; // moves waves, clouds and leaves
  struct Foam {
    glm::vec2 place{0.0f};
    float radius = 1.0f;
    float strength = 1.0f; // 0 to 1
  };
  std::vector<Foam> foam; // white water, behind a boat for example; the first 40 are drawn
  // The inside of a boat, where the surface of the sea must not show. The bow is at -Z.
  struct DryHull {
    glm::mat4 toLocal{1.0f}; // the middle of the deck is at 0, 0, 0
    float halfWidth = 1.0f;
    float halfLength = 2.0f;
    float pointedFrom = 0.5f; // where the sides start to come together, 0 at the stern, 1 at the bow
  };
  std::vector<DryHull> dryHulls; // the first 8 count

  Entity &add(Entity entity); // gives it a new id
  Entity &duplicate(EntityId id);
  void remove(EntityId id);

  Entity *find(EntityId id);
  const Entity *find(EntityId id) const;
  Entity *findByTag(const std::string &tag);

  std::vector<Entity> &entities() { return list; }
  const std::vector<Entity> &entities() const { return list; }

  std::string toJson() const;
  static Scene fromJson(const std::string &text); // throws std::runtime_error

  void save(const std::filesystem::path &path) const;
  static Scene load(const std::filesystem::path &path);

private:
  std::vector<Entity> list;
  EntityId nextId = 1;
};
