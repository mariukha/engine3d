#pragma once

#include "core/Simulation.hpp"

#include <memory>

// The rules of the game, without a window, so that tests can play it too.
// The scene marks its parts with tags: one "player", any number of "coin", one "goal".
class MarbleLevel {
public:
  MarbleLevel(Scene source, const Simulation::ShapeOf &shapeOf);

  // `direction` is where to roll, in the plane of the ground, no longer than 1.
  void control(const glm::vec2 &direction, bool jump);
  void advance(float seconds);

  const Scene &scene() const { return *current; }
  Simulation &simulation() { return *physics; }
  EntityId playerId() const { return player; }
  glm::vec3 playerPosition() const { return current->find(player)->transform.position; }
  glm::vec3 playerVelocity() { return physics->bodyOf(player)->velocity; }

  int coins() const { return collected; }
  int allCoins() const { return total; }
  int falls() const { return fallCount; }
  float time() const { return seconds; }
  bool isWon() const { return won; }
  bool isAtLockedGoal() const { return lockedGoalTime > 0.0f; }

private:
  void step(float dt);

  std::unique_ptr<Scene> current;
  std::unique_ptr<Simulation> physics;
  EntityId player = 0;
  EntityId goal = 0;
  glm::vec3 start{0.0f};
  float lowest = 0.0f;

  glm::vec2 direction{0.0f};
  float jumpWanted = 0.0f; // time left in which a press of the key still counts
  float onGround = 0.0f;   // time left in which the ball may still jump
  float jumpPause = 0.0f;
  int collected = 0;
  int total = 0;
  int fallCount = 0;
  float seconds = 0.0f;
  float lockedGoalTime = 0.0f;
  bool won = false;
};
