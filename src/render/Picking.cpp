#include "render/Picking.hpp"

#include <glm/gtx/intersect.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

bool hitsBounds(const glm::vec3 &origin, const glm::vec3 &direction, const Bounds &bounds) {
  float enter = 0.0f;
  float leave = std::numeric_limits<float>::max();
  for (int i = 0; i < 3; ++i) {
    if (std::abs(direction[i]) < 1e-8f) {
      if (origin[i] < bounds.min[i] || origin[i] > bounds.max[i]) {
        return false;
      }
      continue;
    }
    float a = (bounds.min[i] - origin[i]) / direction[i];
    float b = (bounds.max[i] - origin[i]) / direction[i];
    enter = std::max(enter, std::min(a, b));
    leave = std::min(leave, std::max(a, b));
  }
  return enter <= leave;
}

} // namespace

EntityId pickEntity(const Scene &scene, Assets &assets, const glm::vec3 &origin, const glm::vec3 &direction,
                    float *hitDistance) {
  EntityId best = 0;
  float nearest = std::numeric_limits<float>::max();
  for (const Entity &entity : scene.entities()) {
    if (entity.model.empty()) {
      // Something without a model, a light for example, is a small ball.
      float distance = 0.0f;
      if (glm::intersectRaySphere(origin, direction, entity.transform.position, 0.3f * 0.3f, distance) &&
          distance < nearest) {
        nearest = distance;
        best = entity.id;
      }
      continue;
    }
    const GpuModel &model = assets.model(entity.model);
    glm::mat4 inverse = glm::inverse(entity.transform.matrix());
    // The direction is not normalized, so distances stay comparable between objects.
    glm::vec3 start = glm::vec3(inverse * glm::vec4(origin, 1.0f));
    glm::vec3 ray = glm::vec3(inverse * glm::vec4(direction, 0.0f));
    if (!hitsBounds(start, ray, model.bounds)) {
      continue;
    }
    for (const ModelPart &part : model.data.parts) {
      const auto &vertices = part.mesh.vertices;
      const auto &indices = part.mesh.indices;
      for (size_t i = 0; i + 2 < indices.size(); i += 3) {
        glm::vec2 where(0.0f);
        float distance = 0.0f;
        if (glm::intersectRayTriangle(start, ray, vertices[indices[i]].position,
                                      vertices[indices[i + 1]].position, vertices[indices[i + 2]].position,
                                      where, distance) &&
            distance > 0.0f && distance < nearest) {
          nearest = distance;
          best = entity.id;
        }
      }
    }
  }
  if (best && hitDistance) {
    *hitDistance = nearest;
  }
  return best;
}
