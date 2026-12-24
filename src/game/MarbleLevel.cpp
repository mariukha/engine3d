#include "game/MarbleLevel.hpp"

#include <algorithm>
#include <stdexcept>

namespace {

constexpr float ROLL_STRENGTH = 45.0f; // angular acceleration
constexpr float AIR_PUSH = 5.0f;
constexpr float TOP_SPEED = 9.0f;
constexpr float JUMP_SPEED = 6.2f;
constexpr float FORGIVENESS = 0.12f; // seconds
constexpr float JUMP_PAUSE = 0.25f;  // seconds before the next jump

} // namespace

MarbleLevel::MarbleLevel(Scene source, const Simulation::ShapeOf &shapeOf)
    : current(std::make_unique<Scene>(std::move(source))) {
  lowest = 1e9f;
  for (const Entity &entity : current->entities()) {
    if (entity.tag == "player") {
      player = entity.id;
      start = entity.transform.position;
    } else if (entity.tag == "goal") {
      goal = entity.id;
    } else if (entity.tag == "coin") {
      ++total;
    }
    if (entity.physics) {
      lowest = std::min(lowest, entity.transform.position.y);
    }
  }
  // Into the sea, or far enough below everything.
  const auto &water = current->environment.water;
  lowest = water ? water->level - 1.5f : lowest - 8.0f;
  if (!player || !goal) {
    throw std::runtime_error("A level needs one object tagged \"player\" and one tagged \"goal\"");
  }
  physics = std::make_unique<Simulation>(*current, shapeOf);
  if (!physics->bodyOf(player) || physics->bodyOf(player)->type != BodyType::Dynamic) {
    throw std::runtime_error("The player needs dynamic physics");
  }
}

void MarbleLevel::control(const glm::vec2 &wanted, bool jump) {
  float length = glm::length(wanted);
  direction = length > 1.0f ? wanted / length : wanted;
  if (jump) {
    jumpWanted = FORGIVENESS;
  }
}

void MarbleLevel::advance(float dt) {
  if (won) {
    direction = glm::vec2(0.0f);
  } else {
    seconds += dt;
  }
  lockedGoalTime = std::max(lockedGoalTime - dt, 0.0f);
  physics->advance(dt, [this](float stepTime) { step(stepTime); });

  for (const Simulation::Hit &hit : physics->takeHits()) {
    if (hit.a != player && hit.b != player) {
      continue;
    }
    EntityId other = hit.a == player ? hit.b : hit.a;
    const Entity *entity = current->find(other);
    if (!entity) {
      continue;
    }
    if (entity->tag == "coin") {
      ++collected;
      physics->remove(other);
    } else if (other == goal) {
      if (collected == total) {
        won = true;
      } else {
        lockedGoalTime = 2.5f;
      }
    }
  }
  if (playerPosition().y < lowest) {
    ++fallCount;
    physics->teleport(player, start);
  }
}

void MarbleLevel::step(float dt) {
  Body &ball = *physics->bodyOf(player);

  // What the ball touched in the last step tells whether it stands on something.
  onGround = ball.asleep() ? FORGIVENESS : std::max(onGround - dt, 0.0f);
  jumpPause = std::max(jumpPause - dt, 0.0f);
  for (const PhysicsWorld::Touch &touch : physics->world().touches()) {
    if (touch.sensor) {
      continue;
    }
    bool first = physics->entityOf(touch.a) == player;
    bool second = physics->entityOf(touch.b) == player;
    if ((first && touch.normal.y < -0.6f) || (second && touch.normal.y > 0.6f)) {
      onGround = FORGIVENESS;
    }
  }

  glm::vec3 way(direction.x, 0.0f, direction.y);
  if (glm::length(way) > 0.01f) {
    ball.wake();
    // Pushing gets weaker near the top speed, but only in the direction of the movement.
    float along = glm::dot(ball.velocity, glm::normalize(way));
    float strength = glm::clamp(1.0f - along / TOP_SPEED, 0.0f, 1.0f);
    ball.spin += glm::cross(glm::vec3(0, 1, 0), way) * ROLL_STRENGTH * strength * dt;
    if (onGround <= 0.0f) {
      ball.velocity += way * AIR_PUSH * strength * dt;
    }
  } else if (onGround > 0.0f) {
    ball.spin *= 1.0f / (1.0f + 3.0f * dt); // slows down when nobody pushes
  }

  jumpWanted = std::max(jumpWanted - dt, 0.0f);
  if (jumpWanted > 0.0f && onGround > 0.0f && jumpPause <= 0.0f) {
    ball.velocity.y = std::max(ball.velocity.y, 0.0f) + JUMP_SPEED;
    ball.wake();
    jumpWanted = onGround = 0.0f;
    jumpPause = JUMP_PAUSE;
  }
}
