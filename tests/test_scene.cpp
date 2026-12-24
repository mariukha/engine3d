#include "core/ModelLoader.hpp"
#include "core/Primitives.hpp"
#include "core/Simulation.hpp"

#include <doctest.h>

#include <algorithm>
#include <filesystem>

namespace fs = std::filesystem;

namespace {

Simulation::ModelShape shapeOf(const std::string &model) {
  const auto &names = primitives::names();
  if (model.empty()) {
    return {{glm::vec3(-0.5f), glm::vec3(0.5f)}, {}};
  }
  if (std::find(names.begin(), names.end(), model) != names.end()) {
    return {primitives::model(model).bounds(), {}};
  }
  return {loadModel(fs::path(ENGINE_ASSETS_DIR) / "models" / model).bounds(), {}};
}

Entity block(const std::string &name, glm::vec3 position, glm::vec3 scale, BodyType type) {
  Entity entity;
  entity.name = name;
  entity.model = "cube";
  entity.transform.position = position;
  entity.transform.scale = scale;
  entity.physics = PhysicsSettings{};
  entity.physics->type = type;
  return entity;
}

} // namespace

TEST_CASE("a scene survives saving and loading") {
  Scene scene;
  scene.environment.fog = 0.02f;
  Entity lamp;
  lamp.name = "Лампа \"1\"";
  lamp.tag = "lamp";
  lamp.transform.rotation = glm::quat(glm::radians(glm::vec3(10, 20, 30)));
  lamp.light = LightSettings{{1, 0, 0}, 5, 7};
  lamp.mover = MoverSettings{{1, 2, 3}, 5};
  lamp.turning = {0, 90, 0};
  scene.add(lamp);
  Entity crate = block("Crate", {1, 2, 3}, {2, 2, 2}, BodyType::Dynamic);
  crate.material = MaterialSettings{};
  crate.material->texture = "wood.png";
  crate.material->tiling = 0.5f;
  scene.add(crate);

  std::string text = scene.toJson();
  Scene loaded = Scene::fromJson(text);
  CHECK(loaded.toJson() == text);
  REQUIRE(loaded.entities().size() == 2);
  CHECK(loaded.entities()[0].name == lamp.name);
  CHECK(std::abs(glm::dot(loaded.entities()[0].transform.rotation, lamp.transform.rotation)) > 0.9999f);
  CHECK(loaded.entities()[1].physics->type == BodyType::Dynamic);
  CHECK(loaded.environment.fog == doctest::Approx(0.02f));

  fs::path path = fs::temp_directory_path() / "engine3d_scene.json";
  scene.save(path);
  CHECK(Scene::load(path).toJson() == text);
}

TEST_CASE("wrong scenes are reported") {
  CHECK_THROWS_AS(Scene::fromJson("{"), std::runtime_error);
  CHECK_THROWS_AS(Scene::fromJson("{}"), std::runtime_error);
  CHECK_THROWS_AS(Scene::fromJson(R"({"objects":[{"position":[1,2]}]})"), std::runtime_error);
  CHECK_THROWS_AS(Scene::fromJson(R"({"objects":[{"physics":{"type":"jelly"}}]})"), std::runtime_error);
  CHECK_THROWS_AS(Scene::load("missing.json"), std::runtime_error);
}

TEST_CASE("objects can be found, copied and removed") {
  Scene scene;
  EntityId first = scene.add(block("A", {}, glm::vec3(1), BodyType::Static)).id;
  EntityId copy = scene.duplicate(first).id;
  CHECK(copy != first);
  scene.remove(first);
  CHECK(scene.find(first) == nullptr);
  REQUIRE(scene.find(copy));
  CHECK(scene.find(copy)->name == "A");
}

TEST_CASE("simulation moves the objects of the scene") {
  Scene scene;
  scene.add(block("Floor", {0, -0.5f, 0}, {20, 1, 20}, BodyType::Static));
  EntityId crate = scene.add(block("Crate", {0, 3, 0}, glm::vec3(2), BodyType::Dynamic)).id;
  Simulation simulation(scene, shapeOf);
  for (int i = 0; i < 300; ++i) {
    simulation.advance(1.0f / 60.0f);
  }
  CHECK(scene.find(crate)->transform.position.y == doctest::Approx(1.0f).epsilon(0.02));
  auto hits = simulation.takeHits();
  REQUIRE_FALSE(hits.empty());
  CHECK(hits[0].speed > 4.0f);
  CHECK(simulation.takeHits().empty());
}

TEST_CASE("a mover goes there and back") {
  Scene scene;
  Entity lift = block("Lift", {0, 0, 0}, {2, 0.5f, 2}, BodyType::Static);
  lift.mover = MoverSettings{{0, 4, 0}, 2.0f};
  EntityId id = scene.add(lift).id;
  Simulation simulation(scene, shapeOf);
  for (int i = 0; i < 60; ++i) {
    simulation.advance(1.0f / 60.0f);
  }
  CHECK(scene.find(id)->transform.position.y == doctest::Approx(4.0f).epsilon(0.02));
  for (int i = 0; i < 60; ++i) {
    simulation.advance(1.0f / 60.0f);
  }
  CHECK(std::abs(scene.find(id)->transform.position.y) < 0.05f);
}

TEST_CASE("things float as deep as their draft says and follow the waves") {
  Scene scene;
  scene.environment.water = WaterSettings{};
  scene.environment.water->waves = 0.0f;
  Entity crate = block("Crate", {0, 3, 0}, glm::vec3(1), BodyType::Dynamic);
  crate.physics->draft = 0.3f;
  EntityId light = scene.add(crate).id;
  crate.transform.position.x = 5.0f;
  crate.physics->draft = 1.4f;
  EntityId heavy = scene.add(crate).id;
  Simulation simulation(scene, shapeOf);
  auto run = [&](int frames) {
    for (int i = 0; i < frames; ++i) {
      simulation.advance(1.0f / 60.0f);
    }
  };
  run(600);
  CHECK(simulation.submerged(light) == doctest::Approx(0.3f).epsilon(0.05));
  CHECK(scene.find(light)->transform.position.y == doctest::Approx(0.2f).epsilon(0.15));
  CHECK(scene.find(heavy)->transform.position.y < -5.0f);

  scene.environment.water->waves = 1.5f;
  run(600);
  float worst = 0.0f;
  for (int i = 0; i < 300; ++i) {
    run(1);
    glm::vec3 place = scene.find(light)->transform.position;
    float surface = waterHeight(*scene.environment.water, {place.x, place.z}, scene.time);
    worst = std::max(worst, std::abs(place.y - surface - 0.2f));
  }
  CHECK(worst < 0.35f);
}
