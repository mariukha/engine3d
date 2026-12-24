#include "core/Physics.hpp"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

namespace {

constexpr float MARGIN = 0.02f;    // contacts are found a little before they happen
constexpr float SLOP = 0.004f;     // overlap that is left alone, so that contacts stay
constexpr float STIFFNESS = 30.0f; // contacts push overlapping bodies apart like a damped
constexpr float DAMPING = 10.0f;   // spring: this many swings per second, this much damping
constexpr float MAX_PUSH_SPEED = 3.0f;
constexpr float BOUNCE_SPEED = 0.8f; // slower hits do not bounce
constexpr float QUIET_SPEED = 0.06f;
constexpr float QUIET_SPIN = 0.09f;
constexpr float SLEEP_AFTER = 0.5f;

size_t shapeCount(const Body &body) {
  return body.parts.empty() ? 1 : body.parts.size();
}

PlacedShape placed(const Body &body, size_t index) {
  const Shape &shape = body.parts.empty() ? body.shape : body.parts[index];
  return {shape, body.position + body.rotation * shape.offset, body.rotation};
}

glm::vec3 extent(const PlacedShape &placed) {
  if (placed.shape.type == ShapeType::Sphere) {
    return glm::vec3(placed.shape.radius);
  }
  glm::mat3 axes = glm::mat3_cast(placed.rotation);
  const glm::vec3 &half = placed.shape.halfSize;
  return glm::abs(axes[0]) * half.x + glm::abs(axes[1]) * half.y + glm::abs(axes[2]) * half.z;
}

glm::vec3 speedAt(const Body &body, const glm::vec3 &offset) {
  return body.velocity + glm::cross(body.spin, offset);
}

} // namespace

BodyId PhysicsWorld::add(const Body &source) {
  BodyId id = 0;
  if (freeIds.empty()) {
    id = static_cast<BodyId>(bodies.size());
    bodies.emplace_back();
  } else {
    id = freeIds.back();
    freeIds.pop_back();
  }
  Body &body = bodies[id];
  body = source;
  body.used = true;
  body.sleeping = false;
  body.rotation = glm::normalize(body.rotation);
  if (body.type == BodyType::Dynamic && body.mass > 0.0f) {
    body.inverseMass = 1.0f / body.mass;
    glm::vec3 inertia;
    if (body.shape.type == ShapeType::Sphere) {
      inertia = glm::vec3(0.4f * body.mass * body.shape.radius * body.shape.radius);
    } else {
      glm::vec3 square = body.shape.halfSize * body.shape.halfSize;
      inertia = glm::vec3(square.y + square.z, square.x + square.z, square.x + square.y) * (body.mass / 3.0f);
    }
    body.inverseInertia = 1.0f / inertia;
  } else {
    body.inverseMass = 0.0f;
    body.inverseInertia = glm::vec3(0.0f);
  }
  updateInertia(body);
  return id;
}

void PhysicsWorld::remove(BodyId id) {
  if (!contains(id)) {
    return;
  }
  bodies[id] = Body{};
  freeIds.push_back(id);
  for (auto it = manifolds.begin(); it != manifolds.end();) {
    it = it->first.a == id || it->first.b == id ? manifolds.erase(it) : std::next(it);
  }
  for (auto it = sensorPairs.begin(); it != sensorPairs.end();) {
    it = it->first.first == id || it->first.second == id ? sensorPairs.erase(it) : std::next(it);
  }
  // Something may have been resting on it.
  for (Body &body : bodies) {
    body.wake();
  }
}

void PhysicsWorld::updateInertia(Body &body) {
  glm::mat3 axes = glm::mat3_cast(body.rotation);
  glm::mat3 scaled(axes[0] * body.inverseInertia.x, axes[1] * body.inverseInertia.y,
                   axes[2] * body.inverseInertia.z);
  body.inverseInertiaWorld = scaled * glm::transpose(axes);
}

// Many short steps with one pass over the contacts are steadier than one long step with
// many passes, and cost the same because contacts are searched for only once.
void PhysicsWorld::step(float dt) {
  if (dt <= 0.0f) {
    return;
  }
  findContacts();
  updateSleep(dt);

  std::vector<Manifold *> active;
  for (auto &[key, manifold] : manifolds) {
    if (manifold.active) {
      prepare(manifold);
      active.push_back(&manifold);
    }
  }
  for (Body &body : bodies) {
    body.startPosition = body.position;
    body.startRotation = body.rotation;
  }

  float part = dt / substeps;
  for (int i = 0; i < substeps; ++i) {
    accelerate(part);
    for (Manifold *manifold : active) {
      applyKnownImpulses(*manifold);
    }
    for (Manifold *manifold : active) {
      solve(*manifold, part, true);
    }
    move(part);
    // Pushing overlapping bodies apart adds speed; this pass takes it away again.
    for (Manifold *manifold : active) {
      solve(*manifold, part, false);
    }
  }
  for (Manifold *manifold : active) {
    bounce(*manifold);
  }
  for (Body &body : bodies) {
    body.force = body.torque = glm::vec3(0.0f);
  }
}

void PhysicsWorld::accelerate(float dt) {
  for (Body &body : bodies) {
    if (!body.used || body.type != BodyType::Dynamic || body.sleeping) {
      continue;
    }
    body.velocity += (gravity + body.force * body.inverseMass) * dt;
    body.spin += body.inverseInertiaWorld * body.torque * dt;
    body.velocity *= 1.0f / (1.0f + body.damping * dt);
    body.spin *= 1.0f / (1.0f + body.spinDamping * dt);
  }
}

void PhysicsWorld::findContacts() {
  struct Item {
    BodyId id;
    glm::vec3 min;
    glm::vec3 max;
  };
  std::vector<Item> items;
  for (BodyId id = 0; id < bodies.size(); ++id) {
    if (bodies[id].used) {
      Item item{id, glm::vec3(std::numeric_limits<float>::max()),
                glm::vec3(std::numeric_limits<float>::lowest())};
      for (size_t i = 0; i < shapeCount(bodies[id]); ++i) {
        PlacedShape shape = placed(bodies[id], i);
        glm::vec3 size = extent(shape) + MARGIN;
        item.min = glm::min(item.min, shape.position - size);
        item.max = glm::max(item.max, shape.position + size);
      }
      items.push_back(item);
    }
  }
  // Sorted along one axis, each body only has to look at the few that start before it ends.
  std::sort(items.begin(), items.end(), [](const Item &a, const Item &b) {
    return a.min.x != b.min.x ? a.min.x < b.min.x : a.id < b.id;
  });

  touchList.clear();
  for (auto &[key, manifold] : manifolds) {
    manifold.active = false;
  }
  for (auto &[pair, touched] : sensorPairs) {
    touched = false;
  }

  std::vector<Pair> resting;
  for (size_t i = 0; i < items.size(); ++i) {
    for (size_t j = i + 1; j < items.size() && items[j].min.x <= items[i].max.x; ++j) {
      if (items[i].max.y < items[j].min.y || items[j].max.y < items[i].min.y ||
          items[i].max.z < items[j].min.z || items[j].max.z < items[i].min.z) {
        continue;
      }
      Pair pair = std::minmax(items[i].id, items[j].id);
      const Body &a = bodies[pair.first];
      const Body &b = bodies[pair.second];
      bool dynamicA = a.type == BodyType::Dynamic;
      bool dynamicB = b.type == BodyType::Dynamic;
      if (!dynamicA && !dynamicB) {
        continue;
      }
      auto still = [](const Body &body) {
        return body.sleeping || body.type == BodyType::Static ||
               (body.type == BodyType::Kinematic && glm::length(body.velocity) < 1e-4f);
      };
      if (a.sensor || b.sensor) {
        std::optional<Contact> contact;
        for (size_t s = 0; s < shapeCount(a) && !contact; ++s) {
          for (size_t t = 0; t < shapeCount(b) && !contact; ++t) {
            contact = collide(placed(a, s), placed(b, t), 0.0f);
          }
        }
        if (contact) {
          auto [entry, isNew] = sensorPairs.try_emplace(pair, true);
          entry->second = true;
          touchList.push_back({pair.first, pair.second, contact->normal, contact->points.front().position,
                               0.0f, isNew, true});
        }
        continue;
      }
      if (still(a) && still(b)) {
        resting.push_back(pair);
        continue;
      }
      for (size_t s = 0; s < shapeCount(a); ++s) {
        for (size_t t = 0; t < shapeCount(b); ++t) {
          PlacedShape first = placed(a, s);
          PlacedShape second = placed(b, t);
          if (auto contact = collide(first, second, MARGIN)) {
            Key key{pair.first, pair.second, static_cast<std::uint32_t>(s << 16 | t)};
            updateManifold(key, *contact, first.shape.type, second.shape.type);
          }
        }
      }
    }
  }

  std::sort(resting.begin(), resting.end());
  for (auto it = manifolds.begin(); it != manifolds.end();) {
    bool keep = it->second.active ||
                std::binary_search(resting.begin(), resting.end(), Pair(it->first.a, it->first.b));
    it = keep ? std::next(it) : manifolds.erase(it);
  }
  for (auto it = sensorPairs.begin(); it != sensorPairs.end();) {
    it = it->second ? std::next(it) : sensorPairs.erase(it);
  }
  skipInnerEdges();
}

void PhysicsWorld::updateManifold(const Key &key, const Contact &contact, ShapeType shapeA,
                                  ShapeType shapeB) {
  auto [entry, isNew] = manifolds.try_emplace(key);
  Manifold &manifold = entry->second;
  const Body &a = bodies[key.a];
  const Body &b = bodies[key.b];

  std::vector<SolverPoint> old = std::move(manifold.points);
  manifold.points.clear();
  manifold.a = key.a;
  manifold.b = key.b;
  manifold.normal = contact.normal;
  manifold.friction = std::sqrt(a.friction * b.friction);
  manifold.shapeA = shapeA;
  manifold.shapeB = shapeB;
  manifold.active = true;

  for (const ContactPoint &source : contact.points) {
    SolverPoint point;
    point.position = source.position;
    point.depth = source.depth;
    point.fromA = source.position - a.position;
    point.fromB = source.position - b.position;
    const SolverPoint *nearest = nullptr;
    float nearestDistance = 0.05f * 0.05f;
    for (const SolverPoint &previous : old) {
      glm::vec3 offset = previous.fromA - point.fromA;
      float distance = glm::dot(offset, offset);
      if (distance < nearestDistance) {
        nearestDistance = distance;
        nearest = &previous;
      }
    }
    if (nearest) {
      point.normalImpulse = nearest->normalImpulse;
      point.tangentImpulse[0] = nearest->tangentImpulse[0];
      point.tangentImpulse[1] = nearest->tangentImpulse[1];
    }
    manifold.points.push_back(point);
  }

  const SolverPoint &first = manifold.points.front();
  float speed = -glm::dot(speedAt(b, first.fromB) - speedAt(a, first.fromA), contact.normal);
  touchList.push_back({key.a, key.b, contact.normal, first.position, std::max(speed, 0.0f), isNew, false});
}

// Something that rolls or slides over a floor made of several boxes would trip on the edges
// between them. An edge that lies in the plane of a face the body already stands on is not
// a real edge.
void PhysicsWorld::skipInnerEdges() {
  struct Support {
    glm::vec3 normal; // from the body to the surface
    Manifold *manifold;
    BodyId other;
  };
  std::map<BodyId, std::vector<Support>> supports;
  for (auto &[key, manifold] : manifolds) {
    if (!manifold.active) {
      continue;
    }
    const Body &a = bodies[key.a];
    const Body &b = bodies[key.b];
    if (a.type == BodyType::Dynamic && manifold.shapeB == ShapeType::Box) {
      supports[key.a].push_back({manifold.normal, &manifold, key.b});
    }
    if (b.type == BodyType::Dynamic && manifold.shapeA == ShapeType::Box) {
      supports[key.b].push_back({-manifold.normal, &manifold, key.a});
    }
  }
  for (auto &[body, list] : supports) {
    for (const Support &edge : list) {
      for (const Support &face : list) {
        if (edge.manifold == face.manifold || glm::dot(edge.normal, face.normal) > 0.9999f) {
          continue;
        }
        glm::mat3 axes = glm::mat3_cast(bodies[face.other].rotation);
        bool isFace = false;
        for (int i = 0; i < 3; ++i) {
          isFace |= std::abs(glm::dot(axes[i], face.normal)) > 0.9999f;
        }
        const glm::vec3 &onFace = face.manifold->points.front().position;
        bool samePlane = std::all_of(
            edge.manifold->points.begin(), edge.manifold->points.end(), [&](const SolverPoint &point) {
              return std::abs(glm::dot(point.position - onFace, face.normal)) < 0.012f;
            });
        if (isFace && samePlane) {
          edge.manifold->active = false;
          break;
        }
      }
    }
  }
}

void PhysicsWorld::applyAt(Manifold &manifold, const SolverPoint &point, const glm::vec3 &impulse) {
  Body &a = bodies[manifold.a];
  Body &b = bodies[manifold.b];
  a.velocity -= impulse * a.inverseMass;
  a.spin -= a.inverseInertiaWorld * glm::cross(point.fromA, impulse);
  b.velocity += impulse * b.inverseMass;
  b.spin += b.inverseInertiaWorld * glm::cross(point.fromB, impulse);
}

void PhysicsWorld::prepare(Manifold &manifold) {
  const Body &a = bodies[manifold.a];
  const Body &b = bodies[manifold.b];
  const glm::vec3 &n = manifold.normal;
  manifold.tangent[0] =
      glm::normalize(glm::cross(n, std::abs(n.x) < 0.7f ? glm::vec3(1, 0, 0) : glm::vec3(0, 0, 1)));
  manifold.tangent[1] = glm::cross(n, manifold.tangent[0]);

  auto effectiveMass = [&](const SolverPoint &point, const glm::vec3 &direction) {
    glm::vec3 turnA = glm::cross(point.fromA, direction);
    glm::vec3 turnB = glm::cross(point.fromB, direction);
    float inverse = a.inverseMass + b.inverseMass + glm::dot(turnA, a.inverseInertiaWorld * turnA) +
                    glm::dot(turnB, b.inverseInertiaWorld * turnB);
    return inverse > 0.0f ? 1.0f / inverse : 0.0f;
  };
  for (SolverPoint &point : manifold.points) {
    point.normalMass = effectiveMass(point, n);
    point.tangentMass[0] = effectiveMass(point, manifold.tangent[0]);
    point.tangentMass[1] = effectiveMass(point, manifold.tangent[1]);
    point.approachSpeed = glm::dot(speedAt(b, point.fromB) - speedAt(a, point.fromA), n);
    point.largestImpulse = 0.0f;
  }
}

void PhysicsWorld::applyKnownImpulses(Manifold &manifold) {
  for (const SolverPoint &point : manifold.points) {
    applyAt(manifold, point,
            manifold.normal * point.normalImpulse + manifold.tangent[0] * point.tangentImpulse[0] +
                manifold.tangent[1] * point.tangentImpulse[1]);
  }
}

void PhysicsWorld::solve(Manifold &manifold, float dt, bool separate) {
  const Body &a = bodies[manifold.a];
  const Body &b = bodies[manifold.b];
  const glm::vec3 &n = manifold.normal;
  glm::quat turnA = a.rotation * glm::conjugate(a.startRotation);
  glm::quat turnB = b.rotation * glm::conjugate(b.startRotation);
  glm::vec3 moved = (b.position - b.startPosition) - (a.position - a.startPosition);

  float frequency = glm::two_pi<float>() * std::min(STIFFNESS, 0.25f / dt);
  float first = 2.0f * DAMPING + dt * frequency;
  float second = dt * frequency * first;
  float third = 1.0f / (1.0f + second);

  for (SolverPoint &point : manifold.points) {
    glm::vec3 offset = moved + (turnB * point.fromB - point.fromB) - (turnA * point.fromA - point.fromA);
    float gap = glm::dot(offset, n) - point.depth;

    float push = 0.0f;
    float massScale = 1.0f;
    float softness = 0.0f;
    if (gap > 0.0f) {
      push = gap / dt; // may still close the gap in this step
    } else if (separate) {
      push = std::max(frequency / first * std::min(gap + SLOP, 0.0f), -MAX_PUSH_SPEED);
      massScale = second * third;
      softness = third;
    }
    float speed = glm::dot(speedAt(b, point.fromB) - speedAt(a, point.fromA), n);
    float change = -point.normalMass * massScale * (speed + push) - softness * point.normalImpulse;
    // Bodies can push each other but never pull, so the total stays positive.
    float impulse = std::max(point.normalImpulse + change, 0.0f);
    applyAt(manifold, point, n * (impulse - point.normalImpulse));
    point.normalImpulse = impulse;
    point.largestImpulse = std::max(point.largestImpulse, impulse);
  }
  for (SolverPoint &point : manifold.points) {
    float limit = manifold.friction * point.normalImpulse;
    for (int i = 0; i < 2; ++i) {
      const glm::vec3 &tangent = manifold.tangent[i];
      float speed = glm::dot(speedAt(b, point.fromB) - speedAt(a, point.fromA), tangent);
      float impulse = glm::clamp(point.tangentImpulse[i] - speed * point.tangentMass[i], -limit, limit);
      applyAt(manifold, point, tangent * (impulse - point.tangentImpulse[i]));
      point.tangentImpulse[i] = impulse;
    }
  }
}

void PhysicsWorld::bounce(Manifold &manifold) {
  const Body &a = bodies[manifold.a];
  const Body &b = bodies[manifold.b];
  float bounce = std::max(a.bounce, b.bounce);
  for (SolverPoint &point : manifold.points) {
    if (point.approachSpeed > -BOUNCE_SPEED || point.largestImpulse == 0.0f) {
      continue;
    }
    float speed = glm::dot(speedAt(b, point.fromB) - speedAt(a, point.fromA), manifold.normal);
    float change = -point.normalMass * (speed + bounce * point.approachSpeed);
    float impulse = std::max(point.normalImpulse + change, 0.0f);
    applyAt(manifold, point, manifold.normal * (impulse - point.normalImpulse));
    point.normalImpulse = impulse;
  }
}

void PhysicsWorld::move(float dt) {
  for (Body &body : bodies) {
    if (!body.used) {
      continue;
    }
    if (body.type == BodyType::Static || body.sleeping) {
      continue;
    }
    body.position += body.velocity * dt;
    body.rotation += glm::quat(0.0f, body.spin * (0.5f * dt)) * body.rotation;
    body.rotation = glm::normalize(body.rotation);
    updateInertia(body);
  }
}

// Bodies that touch fall asleep and wake up together. Otherwise the upper part of a stack
// could sleep in the air after the lower part is knocked away.
void PhysicsWorld::updateSleep(float dt) {
  std::vector<BodyId> group(bodies.size());
  std::iota(group.begin(), group.end(), 0);
  auto find = [&group](BodyId id) {
    while (group[id] != id) {
      id = group[id] = group[group[id]];
    }
    return id;
  };

  for (Body &body : bodies) {
    if (!body.used || body.type != BodyType::Dynamic || body.sleeping) {
      continue;
    }
    bool quiet = glm::length(body.velocity) < QUIET_SPEED && glm::length(body.spin) < QUIET_SPIN;
    body.quietTime = quiet ? body.quietTime + dt : 0.0f;
  }
  for (auto &[key, manifold] : manifolds) {
    Body &a = bodies[key.a];
    Body &b = bodies[key.b];
    if (a.type == BodyType::Dynamic && b.type == BodyType::Dynamic) {
      group[find(key.a)] = find(key.b);
    } else if (manifold.active) {
      Body &moving = a.type == BodyType::Dynamic ? a : b;
      Body &other = a.type == BodyType::Dynamic ? b : a;
      if (other.type == BodyType::Kinematic && glm::length(other.velocity) > 1e-4f) {
        moving.quietTime = 0.0f;
      }
    }
  }
  std::map<BodyId, float> quietest;
  for (BodyId id = 0; id < bodies.size(); ++id) {
    if (bodies[id].used && bodies[id].type == BodyType::Dynamic) {
      auto [entry, isNew] = quietest.try_emplace(find(id), bodies[id].quietTime);
      entry->second = std::min(entry->second, bodies[id].quietTime);
    }
  }
  for (BodyId id = 0; id < bodies.size(); ++id) {
    Body &body = bodies[id];
    if (!body.used || body.type != BodyType::Dynamic) {
      continue;
    }
    bool sleep = quietest[find(id)] >= SLEEP_AFTER;
    if (sleep) {
      body.velocity = body.spin = glm::vec3(0.0f);
    } else if (body.sleeping) {
      body.quietTime = 0.0f;
    }
    body.sleeping = sleep;
  }
  for (auto &[key, manifold] : manifolds) {
    auto awake = [this](BodyId id) { return bodies[id].type == BodyType::Dynamic && !bodies[id].sleeping; };
    manifold.active = manifold.active && (awake(key.a) || awake(key.b));
  }
}

std::optional<RayHit> PhysicsWorld::raycast(const glm::vec3 &origin, const glm::vec3 &direction,
                                            float maxDistance, BodyId ignore) const {
  std::optional<RayHit> best;
  glm::vec3 ray = glm::normalize(direction);
  auto consider = [&](BodyId id, float distance, const glm::vec3 &normal) {
    if (distance >= 0.0f && distance <= maxDistance && (!best || distance < best->distance)) {
      best = RayHit{id, distance, origin + ray * distance, normal};
    }
  };
  for (BodyId id = 0; id < bodies.size(); ++id) {
    const Body &body = bodies[id];
    if (!body.used || body.sensor || id == ignore) {
      continue;
    }
    for (size_t part = 0; part < shapeCount(body); ++part) {
      PlacedShape place = placed(body, part);
      if (place.shape.type == ShapeType::Sphere) {
        glm::vec3 toCenter = place.position - origin;
        float along = glm::dot(toCenter, ray);
        float missSquared = glm::dot(toCenter, toCenter) - along * along;
        float radius = place.shape.radius;
        if (missSquared <= radius * radius) {
          float distance = along - std::sqrt(radius * radius - missSquared);
          consider(id, distance, glm::normalize(origin + ray * distance - place.position));
        }
        continue;
      }
      glm::mat3 axes = glm::mat3_cast(body.rotation);
      glm::vec3 start = glm::transpose(axes) * (origin - place.position);
      glm::vec3 local = glm::transpose(axes) * ray;
      float enter = -std::numeric_limits<float>::max();
      float leave = std::numeric_limits<float>::max();
      glm::vec3 normal(0.0f);
      bool hit = true;
      for (int i = 0; i < 3; ++i) {
        float half = place.shape.halfSize[i];
        if (std::abs(local[i]) < 1e-8f) {
          hit = hit && std::abs(start[i]) <= half;
          continue;
        }
        float near = (-half - start[i]) / local[i];
        float far = (half - start[i]) / local[i];
        if (near > far) {
          std::swap(near, far);
        }
        if (near > enter) {
          enter = near;
          normal = axes[i] * (local[i] > 0.0f ? -1.0f : 1.0f);
        }
        leave = std::min(leave, far);
      }
      if (hit && enter <= leave) {
        consider(id, enter, normal);
      }
    }
  }
  return best;
}
