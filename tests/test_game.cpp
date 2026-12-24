#include "core/ModelLoader.hpp"
#include "core/Primitives.hpp"
#include "game/MarbleLevel.hpp"

#include <doctest.h>

#include <algorithm>
#include <filesystem>
#include <functional>
#include <map>

namespace {

Simulation::ModelShape shapeOf(const std::string &name) {
  static std::map<std::string, Bounds> known;
  auto [entry, isNew] = known.try_emplace(name);
  if (isNew) {
    const auto &shapes = primitives::names();
    bool isShape = std::find(shapes.begin(), shapes.end(), name) != shapes.end();
    entry->second = (isShape ? primitives::model(name)
                             : loadModel(std::filesystem::path(ENGINE_ASSETS_DIR) / "models" / name))
                        .bounds();
  }
  return {entry->second, {}};
}

Scene readLevel(const std::string &name) {
  return Scene::load(std::filesystem::path(ENGINE_ASSETS_DIR) / "scenes" / (name + ".json"));
}

// Plays with the same controls as a person: a direction and a jump.
class Bot {
public:
  explicit Bot(const std::string &name) : level(readLevel(name), shapeOf) {}

  glm::vec3 place(const std::string &object) const {
    for (const Entity &entity : level.scene().entities()) {
      if (entity.name == object) {
        return entity.transform.position;
      }
    }
    FAIL("no object called ", object);
    return {};
  }

  // Rolls towards a target, which may move, until `done`.
  void roll(const std::function<glm::vec3()> &target, const std::function<bool()> &done, float speed = 5.0f,
            bool jump = false) {
    for (int frame = 0; frame < 60 * 25; ++frame) {
      if (done() || level.isWon()) {
        return;
      }
      glm::vec3 to = target() - level.playerPosition();
      glm::vec3 velocity = level.playerVelocity();
      glm::vec2 way(to.x, to.z);
      float distance = glm::length(way);
      glm::vec2 wanted =
          distance > 0.01f ? way / distance * std::min(speed, distance * 1.6f) : glm::vec2(0.0f);
      level.control((wanted - glm::vec2(velocity.x, velocity.z)) * 0.8f, jump && frame == 0);
      level.advance(1.0f / 60.0f);
    }
    FAIL("stuck at ", level.playerPosition().x, ", ", level.playerPosition().y, ", ",
         level.playerPosition().z);
  }

  void to(float x, float z, float speed = 5.0f, float close = 0.45f) {
    glm::vec3 target(x, 0, z);
    roll([=] { return target; },
         [this, x, z, close] {
           glm::vec3 p = level.playerPosition();
           return glm::distance(glm::vec2(p.x, p.z), glm::vec2(x, z)) < close;
         },
         speed);
  }

  void wait(const std::function<bool()> &until) {
    glm::vec3 here = level.playerPosition();
    roll([=] { return here; }, until);
  }

  // Runs towards the target and jumps at the edge, which `past` recognises.
  void jump(const std::function<bool(glm::vec3)> &past, const std::function<glm::vec3()> &target) {
    roll(target, [this, past] { return past(level.playerPosition()); }, 6.0f);
    float started = level.time();
    roll(
        target,
        [this, target, started] {
          glm::vec3 p = level.playerPosition();
          bool near = glm::distance(glm::vec2(p.x, p.z), glm::vec2(target().x, target().z)) < 0.6f;
          return level.time() > started + 0.9f && near;
        },
        6.0f, true);
  }

  void ride(const std::string &platform, const std::function<bool()> &until) {
    roll([this, platform] { return place(platform); }, until);
  }

  MarbleLevel level;
};

} // namespace

TEST_CASE("a level needs a player and a goal") {
  CHECK_THROWS(MarbleLevel(Scene{}, shapeOf));
}

TEST_CASE("the ball rolls, brakes and jumps only from the ground") {
  Bot bot("level1");
  MarbleLevel &level = bot.level;
  bot.wait([&] { return level.time() > 1.0f; });
  float rest = level.playerPosition().y;
  float highest = 0.0f;
  for (int i = 0; i < 60; ++i) {
    level.control({0, 0}, true); // the key is hit in every frame
    level.advance(1.0f / 60.0f);
    highest = std::max(highest, level.playerPosition().y - rest);
    if (i == 20) {
      CHECK(level.playerVelocity().y < 4.0f);
    }
  }
  CHECK(highest == doctest::Approx(1.9f).epsilon(0.1));
}

TEST_CASE("falling brings the ball back to the start") {
  Bot bot("level2");
  glm::vec3 start = bot.level.playerPosition();
  for (int i = 0; i < 60 * 12 && bot.level.falls() == 0; ++i) {
    bot.level.control({1, 0}, false);
    bot.level.advance(1.0f / 60.0f);
  }
  CHECK(bot.level.falls() == 1);
  bot.level.control({0, 0}, false);
  bot.level.advance(1.0f / 60.0f);
  CHECK(glm::distance(bot.level.playerPosition(), start) < 0.5f);
}

TEST_CASE("the first level can be finished") {
  Bot bot("level1");
  bot.to(-3, -2);
  CHECK(bot.level.coins() == 1);
  bot.to(3, -4);
  bot.to(0, -8, 3);
  bot.to(0, -12, 7);
  bot.to(0, -22, 7);
  bot.to(4.5f, -24);
  bot.to(-4, -26);
  bot.to(0, -31, 3);
  bot.to(0, -39);
  bot.to(0, -47);
  bot.to(-3, -49.7f);
  CHECK(bot.level.coins() == bot.level.allCoins());
  bot.to(0, -53.7f);
  CHECK(bot.level.isWon());
  CHECK(bot.level.falls() == 0);
}

TEST_CASE("the second level can be finished") {
  Bot bot("level2");
  MarbleLevel &level = bot.level;
  auto at = [](float x, float z) { return [=] { return glm::vec3(x, 0, z); }; };
  auto beyondZ = [](float z) { return [=](glm::vec3 p) { return p.z < z; }; };
  bot.to(-2.3f, -2, 4);
  bot.to(0, 0, 3);
  bot.jump(beyondZ(-3.1f), at(0, -6.8f));
  bot.jump(beyondZ(-8.6f), at(0, -12.6f));
  bot.to(0, -11.4f, 2);
  auto shuttle = [&] { return bot.place("Shuttle"); };
  bot.wait([&] { return shuttle().z < -21.0f; });
  bot.wait([&] { return shuttle().z > -19.0f; }); // on its way back
  bot.jump(beyondZ(-14.1f), shuttle);
  bot.ride("Shuttle", [&] { return shuttle().z < -25.3f; });
  bot.jump(beyondZ(-26.4f), at(0, -30.6f));
  bot.to(2, -31.4f, 3);
  auto lift = [&] { return bot.place("Lift"); };
  bot.wait([&] { return lift().y < 0.5f; });
  bot.jump([](glm::vec3 p) { return p.x > 2.5f; }, lift);
  bot.ride("Lift", [&] { return lift().y > 6.35f; });
  bot.to(10, -31.4f, 4);
  bot.to(15, -31.4f, 4);
  bot.to(20, -31.4f, 4);
  bot.to(22, -34.5f, 4);
  CHECK(level.coins() == level.allCoins());
  bot.to(25, -31.4f, 4);
  CHECK(level.isWon());
  CHECK(level.falls() == 0);
}

TEST_CASE("the third level can be finished") {
  Bot bot("level3");
  MarbleLevel &level = bot.level;
  auto at = [](float x, float z) { return [=] { return glm::vec3(x, 0, z); }; };
  auto beyondZ = [](float z) { return [=](glm::vec3 p) { return p.z < z; }; };
  bot.to(0, -2.5f, 3);
  bot.to(0, -13, 4);
  bot.to(0, -18, 3);
  bot.to(8, -18, 4);
  bot.to(15, -18, 4);
  bot.to(16, -20.7f, 4);
  bot.to(21.5f, -21.3f, 5);
  bot.to(21.5f, -18, 5);
  bot.to(21.3f, -21.5f, 5);
  bot.to(17.5f, -21.6f, 5);
  auto first = [&] { return bot.place("Raft 1"); };
  bot.wait([&] { return first().x > 18.2f; });
  bot.jump(beyondZ(-22.6f), first);
  bot.ride("Raft 1", [&] { return first().x < 15.6f; });
  bot.jump(beyondZ(-26.8f), at(16.5f, -30.8f));
  auto second = [&] { return bot.place("Raft 2"); };
  bot.wait([&] { return second().x < 16.9f; });
  bot.jump(beyondZ(-32.0f), second);
  bot.ride("Raft 2", [&] { return second().x > 18.0f; });
  bot.jump(beyondZ(-36.8f), at(18.7f, -41.0f));
  bot.to(21, -44, 4);
  CHECK(level.coins() == level.allCoins());
  bot.to(18.5f, -46, 4);
  CHECK(level.isWon());
}
