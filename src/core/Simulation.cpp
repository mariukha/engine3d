#include "core/Simulation.hpp"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

// Slows down at both ends.
glm::vec3 moverOffset(const MoverSettings &mover, double time) {
  float seconds = std::max(mover.seconds, 0.1f);
  auto phase = static_cast<float>(std::fmod(time, static_cast<double>(seconds)) / seconds);
  return mover.offset * (0.5f - 0.5f * std::cos(glm::two_pi<float>() * phase));
}

} // namespace

Simulation::Simulation(Scene &scene, const ShapeOf &shapeOf)
    : scene(scene), shapeOf(shapeOf), time(scene.time) {
  for (const Entity &entity : scene.entities()) {
    createBody(entity);
  }
}

EntityId Simulation::add(Entity entity) {
  const Entity &added = scene.add(std::move(entity));
  createBody(added);
  return added.id;
}

void Simulation::createBody(const Entity &entity) {
  if (entity.mover) {
    moverStarts[entity.id] = entity.transform.position;
  }
  if (!entity.physics) {
    return;
  }
  const PhysicsSettings &settings = *entity.physics;
  const ModelShape shape = shapeOf(entity.model);
  Bounds bounds = shape.bounds;
  if (shape.collider.body) {
    const Shape &own = *shape.collider.body;
    bounds = {own.offset - own.halfSize, own.offset + own.halfSize};
  }
  const glm::vec3 scale = glm::abs(entity.transform.scale);
  // Even a flat model gets some thickness, or things would fall through it.
  glm::vec3 half = glm::max(bounds.halfSize() * scale, glm::vec3(0.02f));

  Body body;
  body.type = settings.type;
  if (entity.mover && body.type == BodyType::Static) {
    body.type = BodyType::Kinematic;
  }
  body.shape.type = settings.shape;
  body.shape.halfSize = half;
  body.shape.radius = std::max({half.x, half.y, half.z});
  body.mass = std::max(settings.mass, 0.001f);
  body.friction = settings.friction;
  body.bounce = settings.bounce;
  body.sensor = settings.sensor;

  Link link;
  link.centerOffset = bounds.center() * entity.transform.scale;
  link.start = entity.transform.position;
  link.draft = settings.draft;
  for (Shape part : shape.collider.parts) {
    part.offset = part.offset * entity.transform.scale - link.centerOffset;
    part.halfSize *= scale;
    body.parts.push_back(part);
  }
  body.rotation = entity.transform.rotation;
  body.position = entity.transform.position + body.rotation * link.centerOffset;
  link.previousPosition = body.position;
  link.previousRotation = body.rotation;
  link.body = physics.add(body);
  links[entity.id] = link;
  owners[link.body] = entity.id;
}

float Simulation::submerged(EntityId id) const {
  auto link = links.find(id);
  return link == links.end() ? 0.0f : link->second.submerged;
}

Body *Simulation::bodyOf(EntityId id) {
  auto link = links.find(id);
  return link == links.end() ? nullptr : &physics.body(link->second.body);
}

EntityId Simulation::entityOf(BodyId id) const {
  auto owner = owners.find(id);
  return owner == owners.end() ? 0 : owner->second;
}

void Simulation::remove(EntityId id) {
  auto link = links.find(id);
  if (link != links.end()) {
    physics.remove(link->second.body);
    owners.erase(link->second.body);
    links.erase(link);
  }
  moverStarts.erase(id);
  scene.remove(id);
}

void Simulation::teleport(EntityId id, const glm::vec3 &position) {
  auto link = links.find(id);
  if (link != links.end()) {
    teleport(id, position, physics.body(link->second.body).rotation);
  }
}

void Simulation::teleport(EntityId id, const glm::vec3 &position, const glm::quat &rotation) {
  auto link = links.find(id);
  if (link == links.end()) {
    return;
  }
  Body &body = physics.body(link->second.body);
  body.rotation = rotation;
  body.position = position + rotation * link->second.centerOffset;
  body.velocity = body.spin = glm::vec3(0.0f);
  body.wake();
  link->second.previousPosition = body.position;
  link->second.previousRotation = rotation;
  Entity &entity = *scene.find(id);
  entity.transform.position = position;
  entity.transform.rotation = rotation;
}

void Simulation::advance(float seconds, const std::function<void(float)> &beforeStep) {
  // After a long pause the world continues from where it was instead of catching up.
  leftover += std::min(seconds, 0.1f);
  while (leftover >= STEP) {
    leftover -= STEP;
    if (beforeStep) {
      beforeStep(STEP);
    }
    step();
  }
  scene.time = static_cast<float>(time);
  writeBack(leftover / STEP);
}

void Simulation::step() {
  time += STEP;
  for (auto &[id, link] : links) {
    Body &body = physics.body(link.body);
    link.previousPosition = body.position;
    link.previousRotation = body.rotation;
    if (body.type != BodyType::Kinematic) {
      continue;
    }
    const Entity *entity = scene.find(id);
    if (entity && entity->mover) {
      glm::vec3 target = link.start + moverOffset(*entity->mover, time) + body.rotation * link.centerOffset;
      body.velocity = (target - body.position) / STEP;
    }
    if (entity) {
      body.spin = glm::radians(entity->turning);
    }
  }
  applyWater();
  physics.step(STEP);
  for (const PhysicsWorld::Touch &touch : physics.touches()) {
    if (touch.isNew) {
      hits.push_back({entityOf(touch.a), entityOf(touch.b), touch.position, touch.speed, touch.sensor});
    }
  }
}

// Splits every body into upright columns. Each is lifted by the water it displaces, so a long
// body follows the slope of a wave.
void Simulation::applyWater() {
  if (!scene.environment.water) {
    return;
  }
  const WaterSettings &water = *scene.environment.water;
  const auto now = static_cast<float>(time);
  const float gravity = glm::length(physics.gravity);
  for (auto &[id, link] : links) {
    Body &body = physics.body(link.body);
    link.submerged = 0.0f;
    if (body.type != BodyType::Dynamic) {
      continue;
    }
    glm::vec3 half =
        body.shape.type == ShapeType::Sphere ? glm::vec3(body.shape.radius * 0.8f) : body.shape.halfSize;
    if (body.position.y - glm::length(half) > water.level + water.waves) {
      continue;
    }
    glm::mat3 axes = glm::mat3_cast(body.rotation);
    // Height of the body above and below its middle, whichever side is up.
    float reach = std::abs(axes[0].y) * half.x + std::abs(axes[1].y) * half.y + std::abs(axes[2].y) * half.z;
    int columnsX = std::clamp(static_cast<int>(std::ceil(half.x)), 2, 5);
    int columnsZ = std::clamp(static_cast<int>(std::ceil(half.z)), 2, 5);
    int columnsY = std::clamp(static_cast<int>(std::ceil(half.y)), 2, 5);
    float share = 1.0f / static_cast<float>(columnsX * columnsZ * columnsY);
    float slice = reach / static_cast<float>(columnsY);
    float weight = body.mass * gravity;
    for (int x = 0; x < columnsX; ++x) {
      for (int y = 0; y < columnsY; ++y) {
        for (int z = 0; z < columnsZ; ++z) {
          auto place = [](int index, int count, float size) {
            return ((static_cast<float>(index) + 0.5f) / static_cast<float>(count) * 2.0f - 1.0f) * size;
          };
          glm::vec3 point =
              body.position + axes * glm::vec3(place(x, columnsX, half.x), place(y, columnsY, half.y),
                                               place(z, columnsZ, half.z));
          float depth = waterHeight(water, {point.x, point.z}, now) - point.y;
          float wet = glm::clamp(depth / (2.0f * slice) + 0.5f, 0.0f, 1.0f) * share;
          if (wet <= 0.0f) {
            continue;
          }
          link.submerged += wet;
          glm::vec3 lift(0.0f, weight * wet / std::max(link.draft, 0.05f), 0.0f);
          glm::vec3 drag = body.velocityAt(point) * glm::vec3(-0.7f, -2.6f, -0.7f) * body.mass * wet /
                           std::max(link.draft, 0.05f);
          body.applyForceAt(lift + drag, point);
        }
      }
    }
  }
}

// Frames fall between physics steps, so objects are shown between the last two of them.
void Simulation::writeBack(float fraction) {
  for (Entity &entity : scene.entities()) {
    auto found = links.find(entity.id);
    if (found != links.end() && physics.body(found->second.body).type != BodyType::Static) {
      const Link &link = found->second;
      const Body &body = physics.body(link.body);
      entity.transform.rotation = glm::slerp(link.previousRotation, body.rotation, fraction);
      entity.transform.position = glm::mix(link.previousPosition, body.position, fraction) -
                                  entity.transform.rotation * link.centerOffset;
      continue;
    }
    double now = time + leftover;
    auto start = moverStarts.find(entity.id);
    if (entity.mover && start != moverStarts.end()) {
      entity.transform.position = start->second + moverOffset(*entity.mover, now);
    }
    if (entity.turning != glm::vec3(0.0f)) {
      entity.transform.rotation =
          glm::quat(glm::radians(entity.turning) * static_cast<float>(std::fmod(now, 360.0)));
    }
  }
}

std::vector<Simulation::Hit> Simulation::takeHits() {
  return std::exchange(hits, {});
}
