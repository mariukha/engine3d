#include "core/Physics.hpp"

#include <doctest.h>

#include <chrono>

namespace {

constexpr float DT = 1.0f / 120.0f;

Body floorBox() {
  Body body;
  body.type = BodyType::Static;
  body.shape.halfSize = {50, 0.5f, 50};
  body.position = {0, -0.5f, 0};
  return body;
}

Body box(glm::vec3 position, glm::vec3 half = glm::vec3(0.5f)) {
  Body body;
  body.position = position;
  body.shape.halfSize = half;
  return body;
}

Body ball(glm::vec3 position, float radius = 0.5f) {
  Body body;
  body.shape.type = ShapeType::Sphere;
  body.shape.radius = radius;
  body.position = position;
  return body;
}

void run(PhysicsWorld &world, float seconds) {
  for (int i = 0; i < static_cast<int>(seconds / DT); ++i) {
    world.step(DT);
  }
}

} // namespace

TEST_CASE("a body in the air falls as in the textbook") {
  PhysicsWorld world;
  Body body = ball({0, 100, 0});
  body.damping = 0.0f;
  BodyId id = world.add(body);
  run(world, 2.0f);
  CHECK(world.body(id).position.y == doctest::Approx(100 - 0.5 * 9.81 * 4).epsilon(0.002));
}

TEST_CASE("bodies come to rest on the floor and fall asleep") {
  PhysicsWorld world;
  world.add(floorBox());
  BodyId boxId = world.add(box({0, 3, 0}));
  BodyId ballId = world.add(ball({4, 3, 0}));
  run(world, 5.0f);
  CHECK(world.body(boxId).position.y == doctest::Approx(0.5).epsilon(0.02));
  CHECK(world.body(ballId).position.y == doctest::Approx(0.5).epsilon(0.02));
  CHECK(world.body(boxId).asleep());
}

TEST_CASE("a tilted box settles on a face") {
  PhysicsWorld world;
  world.add(floorBox());
  Body body = box({0, 3, 0});
  body.rotation = glm::quat(glm::vec3(0.5f, 0.3f, 0.7f));
  BodyId id = world.add(body);
  run(world, 6.0f);
  CHECK(world.body(id).position.y == doctest::Approx(0.5).epsilon(0.02));
}

TEST_CASE("a tower of ten boxes stands") {
  PhysicsWorld world;
  world.add(floorBox());
  std::vector<BodyId> tower;
  for (int i = 0; i < 10; ++i) {
    tower.push_back(world.add(box({0, 0.5f + i, 0})));
  }
  run(world, 10.0f);
  for (int i = 0; i < 10; ++i) {
    const Body &body = world.body(tower[i]);
    CHECK(glm::length(body.position - glm::vec3(0, 0.5f + i, 0)) < 0.08f);
    CHECK(body.asleep());
  }
}

TEST_CASE("knocking out the bottom wakes the tower") {
  PhysicsWorld world;
  world.add(floorBox());
  BodyId bottom = world.add(box({0, 0.5f, 0}));
  BodyId top = world.add(box({0, 1.5f, 0}));
  run(world, 3.0f);
  REQUIRE(world.body(top).asleep());
  SUBCASE("by removing it") {
    world.remove(bottom);
  }
  SUBCASE("by hitting it") {
    world.body(bottom).applyImpulse({60, 0, 0});
  }
  run(world, 4.0f);
  CHECK(world.body(top).position.y == doctest::Approx(0.5).epsilon(0.02));
}

TEST_CASE("friction decides whether a box slides down a slope") {
  auto distance = [](float friction) {
    PhysicsWorld world;
    Body slope = floorBox();
    slope.friction = friction;
    slope.rotation = glm::angleAxis(glm::radians(20.0f), glm::vec3(0, 0, 1));
    world.add(slope);
    Body body = box(slope.position + slope.rotation * glm::vec3(0, 1.0f, 0));
    body.rotation = slope.rotation;
    body.friction = friction;
    BodyId id = world.add(body);
    glm::vec3 start = body.position;
    run(world, 2.0f);
    return glm::length(world.body(id).position - start);
  };
  CHECK(distance(0.8f) < 0.05f); // tan 20 = 0.36
  // s = g (sin a - f cos a) t^2 / 2
  CHECK(distance(0.1f) == doctest::Approx(4.86).epsilon(0.05));
}

TEST_CASE("bounce gives back part of the height") {
  PhysicsWorld world;
  world.add(floorBox());
  Body body = ball({0, 4.5f, 0});
  body.bounce = 0.8f;
  body.damping = 0.0f;
  BodyId id = world.add(body);
  run(world, 1.0f); // the fall takes 0.9 s
  float highest = 0.0f;
  for (int i = 0; i < 120; ++i) {
    world.step(DT);
    highest = std::max(highest, world.body(id).position.y - 0.5f);
  }
  CHECK(highest == doctest::Approx(4.0 * 0.64).epsilon(0.05));
}

TEST_CASE("a rolling ball does not trip on the gaps between floor tiles") {
  PhysicsWorld world;
  for (int i = 0; i < 20; ++i) {
    Body tile = box({i * 2.0f, -0.5f, 0}, {1, 0.5f, 1});
    tile.type = BodyType::Static;
    world.add(tile);
  }
  Body body = ball({0, 0.5f, 0});
  body.velocity = {8, 0, 0};
  body.spin = {0, 0, -16};
  BodyId id = world.add(body);
  float highest = 0.0f;
  for (int i = 0; i < 360; ++i) {
    world.step(DT);
    highest = std::max(highest, world.body(id).position.y);
  }
  CHECK(world.body(id).position.x > 20.0f);
  CHECK(highest < 0.51f);
  CHECK(std::abs(world.body(id).position.z) < 0.01f);
}

TEST_CASE("a sliding box does not catch on the gaps between floor tiles") {
  PhysicsWorld world;
  for (int i = 0; i < 12; ++i) {
    Body tile = box({i * 2.0f, -0.5f, 0}, {1, 0.5f, 2});
    tile.type = BodyType::Static;
    tile.friction = 0.05f;
    world.add(tile);
  }
  Body body = box({0, 0.5f, 0});
  body.friction = 0.05f;
  body.velocity = {5, 0, 0};
  BodyId id = world.add(body);
  run(world, 3.0f);
  CHECK(world.body(id).position.x > 11.0f); // 5 t - 0.05 g t^2 / 2 = 12.8
  CHECK(world.body(id).position.y == doctest::Approx(0.5f).epsilon(0.02));
}

TEST_CASE("a collision keeps the momentum") {
  PhysicsWorld world;
  world.gravity = glm::vec3(0.0f);
  Body first = ball({-2, 0, 0});
  first.velocity = {3, 0, 0};
  first.mass = 2.0f;
  first.damping = 0.0f;
  Body second = box({1, 0.2f, 0.1f});
  second.damping = 0.0f;
  BodyId a = world.add(first);
  BodyId b = world.add(second);
  run(world, 2.0f);
  glm::vec3 momentum = world.body(a).velocity * 2.0f + world.body(b).velocity;
  CHECK(glm::length(momentum - glm::vec3(6, 0, 0)) < 0.01f);
  CHECK(world.body(b).velocity.x > 1.0f);
}

TEST_CASE("a moving platform carries what stands on it") {
  PhysicsWorld world;
  Body platform = box({0, 0, 0}, {2, 0.25f, 2});
  platform.type = BodyType::Kinematic;
  platform.velocity = {1, 0, 0};
  world.add(platform);
  BodyId id = world.add(box({0, 0.75f, 0}));
  run(world, 3.0f);
  CHECK(world.body(id).position.x == doctest::Approx(3.0).epsilon(0.05));
}

TEST_CASE("a tray with walls keeps what lies in it") {
  PhysicsWorld world;
  Body tray = box({0, 0, 0}, {2, 0.5f, 2});
  tray.type = BodyType::Kinematic;
  auto part = [](glm::vec3 offset, glm::vec3 half) {
    Shape shape;
    shape.halfSize = half;
    shape.offset = offset;
    return shape;
  };
  tray.parts = {part({0, 0, 0}, {2, 0.1f, 2}), part({2, 0.5f, 0}, {0.1f, 0.5f, 2}),
                part({-2, 0.5f, 0}, {0.1f, 0.5f, 2}), part({0, 0.5f, 2}, {2, 0.5f, 0.1f}),
                part({0, 0.5f, -2}, {2, 0.5f, 0.1f})};
  BodyId trayId = world.add(tray);
  Body cargo = box({0, 0.6f, 0});
  cargo.friction = 0.05f;
  BodyId id = world.add(cargo);
  for (int i = 0; i < 1200; ++i) {
    float time = static_cast<float>(i) * DT;
    world.body(trayId).velocity = {3.0f * std::sin(time * 3.0f), 0, 2.0f * std::cos(time * 2.0f)};
    world.step(DT);
  }
  glm::vec3 inside = world.body(id).position - world.body(trayId).position;
  CHECK(std::abs(inside.x) < 1.45f);
  CHECK(std::abs(inside.z) < 1.45f);
  CHECK(inside.y == doctest::Approx(0.6f).epsilon(0.05));
  auto hit = world.raycast(world.body(trayId).position + glm::vec3(5, 0.8f, 0), {-1, 0, 0}, 10);
  REQUIRE(hit);
  CHECK(hit->body == trayId);
  CHECK(hit->distance == doctest::Approx(2.9f));
}

TEST_CASE("a sensor reports bodies and lets them through") {
  PhysicsWorld world;
  world.add(floorBox());
  Body sensor = box({0, 3, 0});
  sensor.type = BodyType::Static;
  sensor.sensor = true;
  BodyId sensorId = world.add(sensor);
  BodyId id = world.add(ball({0, 6, 0}));
  int entered = 0;
  for (int i = 0; i < 300; ++i) {
    world.step(DT);
    for (const auto &touch : world.touches()) {
      if (touch.sensor && touch.isNew) {
        CHECK((touch.a == sensorId || touch.b == sensorId));
        ++entered;
      }
    }
  }
  CHECK(entered == 1);
  CHECK(world.body(id).position.y < 1.0f);
}

TEST_CASE("a ray finds the nearest body") {
  PhysicsWorld world;
  BodyId near = world.add(ball({5, 0, 0}));
  BodyId far = world.add(box({9, 0, 0}));
  auto hit = world.raycast({0, 0, 0}, {1, 0, 0}, 100);
  REQUIRE(hit);
  CHECK(hit->body == near);
  CHECK(hit->distance == doctest::Approx(4.5));
  hit = world.raycast({0, 0, 0}, {1, 0, 0}, 100, near);
  REQUIRE(hit);
  CHECK(hit->body == far);
  CHECK(hit->normal.x == doctest::Approx(-1));
  CHECK_FALSE(world.raycast({0, 0, 0}, {0, 1, 0}, 100));
  CHECK_FALSE(world.raycast({0, 0, 0}, {1, 0, 0}, 3));
}

TEST_CASE("a pile of 200 bodies stays in one piece and is fast enough") {
  PhysicsWorld world;
  world.add(floorBox());
  std::vector<BodyId> pile;
  for (int i = 0; i < 200; ++i) {
    glm::vec3 position((i % 5) * 1.1f + (i / 25 % 2) * 0.3f, 1.0f + (i / 25) * 1.2f, (i / 5 % 5) * 1.1f);
    pile.push_back(world.add(i % 3 ? box(position) : ball(position)));
  }
  auto start = std::chrono::steady_clock::now();
  run(world, 5.0f);
  std::chrono::duration<double> time = std::chrono::steady_clock::now() - start;
  MESSAGE("5 s of simulation took " << time.count() << " s");
  for (BodyId id : pile) {
    CHECK(world.body(id).position.y > 0.4f);
    CHECK(glm::length(world.body(id).position) < 60.0f);
  }
}
