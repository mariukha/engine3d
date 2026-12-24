#include "core/Physics.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

std::optional<Contact> sphereSphere(const PlacedShape &a, const PlacedShape &b, float margin) {
  glm::vec3 delta = b.position - a.position;
  float distance = glm::length(delta);
  float depth = a.shape.radius + b.shape.radius - distance;
  if (depth < -margin) {
    return std::nullopt;
  }
  Contact contact;
  contact.normal = distance > 1e-6f ? delta / distance : glm::vec3(0, 1, 0);
  contact.points.push_back({a.position + contact.normal * (a.shape.radius - depth * 0.5f), depth});
  return contact;
}

std::optional<Contact> boxSphere(const PlacedShape &box, const PlacedShape &sphere, float margin) {
  glm::mat3 axes = glm::mat3_cast(box.rotation);
  glm::vec3 local = glm::transpose(axes) * (sphere.position - box.position);
  const glm::vec3 &half = box.shape.halfSize;
  glm::vec3 closest = glm::clamp(local, -half, half);
  glm::vec3 delta = local - closest;
  float distance = glm::length(delta);

  glm::vec3 normal(0.0f);
  float depth = 0.0f;
  if (distance > 1e-6f) {
    normal = delta / distance;
    depth = sphere.shape.radius - distance;
  } else {
    // The centre is inside the box: leave through the nearest face.
    glm::vec3 toFace = half - glm::abs(local);
    int axis = toFace.x < toFace.y ? (toFace.x < toFace.z ? 0 : 2) : (toFace.y < toFace.z ? 1 : 2);
    normal[axis] = local[axis] < 0.0f ? -1.0f : 1.0f;
    closest[axis] = normal[axis] * half[axis];
    depth = sphere.shape.radius + toFace[axis];
  }
  if (depth < -margin) {
    return std::nullopt;
  }
  Contact contact;
  contact.normal = axes * normal;
  contact.points.push_back({box.position + axes * closest, depth});
  return contact;
}

// Cuts off the part of the polygon where dot(normal, p) > offset.
std::vector<glm::vec3> clip(const std::vector<glm::vec3> &polygon, const glm::vec3 &normal, float offset) {
  std::vector<glm::vec3> result;
  for (size_t i = 0; i < polygon.size(); ++i) {
    const glm::vec3 &current = polygon[i];
    const glm::vec3 &next = polygon[(i + 1) % polygon.size()];
    float a = glm::dot(normal, current) - offset;
    float b = glm::dot(normal, next) - offset;
    if (a <= 0.0f) {
      result.push_back(current);
    }
    if ((a < 0.0f && b > 0.0f) || (a > 0.0f && b < 0.0f)) {
      result.push_back(current + (next - current) * (a / (a - b)));
    }
  }
  return result;
}

// `normal` points out of the reference box.
Contact faceContact(const PlacedShape &reference, const glm::mat3 &referenceAxes, int axis,
                    const PlacedShape &other, const glm::mat3 &otherAxes, const glm::vec3 &normal,
                    float margin) {
  // The face of the other box that looks most directly at the reference face.
  int otherAxis = 0;
  float best = -1.0f;
  for (int i = 0; i < 3; ++i) {
    float alignment = std::abs(glm::dot(otherAxes[i], normal));
    if (alignment > best) {
      best = alignment;
      otherAxis = i;
    }
  }
  float side = glm::dot(otherAxes[otherAxis], normal) > 0.0f ? -1.0f : 1.0f;
  int u = (otherAxis + 1) % 3;
  int v = (otherAxis + 2) % 3;
  glm::vec3 center = other.position + otherAxes[otherAxis] * side * other.shape.halfSize[otherAxis];
  glm::vec3 right = otherAxes[u] * other.shape.halfSize[u];
  glm::vec3 up = otherAxes[v] * other.shape.halfSize[v];
  std::vector<glm::vec3> polygon = {center - right - up, center + right - up, center + right + up,
                                    center - right + up};

  for (int i = 0; i < 3; ++i) {
    if (i == axis) {
      continue;
    }
    float middle = glm::dot(referenceAxes[i], reference.position);
    float half = reference.shape.halfSize[i];
    polygon = clip(polygon, referenceAxes[i], middle + half);
    polygon = clip(polygon, -referenceAxes[i], half - middle);
  }

  Contact contact;
  contact.normal = normal;
  float surface = glm::dot(normal, reference.position) + reference.shape.halfSize[axis];
  for (const glm::vec3 &point : polygon) {
    float depth = surface - glm::dot(normal, point);
    if (depth >= -margin) {
      contact.points.push_back({point + normal * (depth * 0.5f), depth});
    }
  }
  return contact;
}

std::optional<Contact> boxBox(const PlacedShape &a, const PlacedShape &b, float margin) {
  const glm::mat3 axesA = glm::mat3_cast(a.rotation);
  const glm::mat3 axesB = glm::mat3_cast(b.rotation);
  const glm::vec3 delta = b.position - a.position;

  auto reach = [](const PlacedShape &body, const glm::mat3 &axes, const glm::vec3 &axis) {
    const glm::vec3 &half = body.shape.halfSize;
    return std::abs(glm::dot(axes[0], axis)) * half.x + std::abs(glm::dot(axes[1], axis)) * half.y +
           std::abs(glm::dot(axes[2], axis)) * half.z;
  };

  struct Best {
    float depth = std::numeric_limits<float>::max();
    glm::vec3 normal{0.0f};
    int first = -1;
    int second = -1;
  } face, edge;

  // Two boxes are apart exactly when one of these 15 directions separates them.
  auto test = [&](const glm::vec3 &axis, int first, int second, Best &best) {
    float distance = glm::dot(delta, axis);
    float depth = reach(a, axesA, axis) + reach(b, axesB, axis) - std::abs(distance);
    if (depth < -margin) {
      return false;
    }
    // The small bonus keeps the chosen face from changing between equal ones.
    if (depth < best.depth - 1e-4f) {
      best = {depth, distance < 0.0f ? -axis : axis, first, second};
    }
    return true;
  };
  for (int i = 0; i < 3; ++i) {
    if (!test(axesA[i], i, -1, face)) {
      return std::nullopt;
    }
  }
  for (int i = 0; i < 3; ++i) {
    if (!test(axesB[i], -1, i, face)) {
      return std::nullopt;
    }
  }
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) {
      glm::vec3 axis = glm::cross(axesA[i], axesB[j]);
      float length = glm::length(axis);
      if (length > 1e-3f && !test(axis / length, i, j, edge)) {
        return std::nullopt;
      }
    }
  }

  // Faces give several contact points and so a steadier rest; edges have to be clearly better.
  if (edge.first >= 0 && edge.depth < face.depth * 0.95f - 0.005f) {
    glm::vec3 pointA = a.position;
    glm::vec3 pointB = b.position;
    for (int i = 0; i < 3; ++i) {
      if (i != edge.first) {
        float sign = glm::dot(axesA[i], edge.normal) > 0.0f ? 1.0f : -1.0f;
        pointA += axesA[i] * sign * a.shape.halfSize[i];
      }
      if (i != edge.second) {
        float sign = glm::dot(axesB[i], edge.normal) > 0.0f ? -1.0f : 1.0f;
        pointB += axesB[i] * sign * b.shape.halfSize[i];
      }
    }
    // The nearest points of the two edges.
    const glm::vec3 &u = axesA[edge.first];
    const glm::vec3 &v = axesB[edge.second];
    glm::vec3 w = pointA - pointB;
    float uv = glm::dot(u, v);
    float denominator = 1.0f - uv * uv;
    float s = (uv * glm::dot(v, w) - glm::dot(u, w)) / denominator;
    float t = (glm::dot(v, w) - uv * glm::dot(u, w)) / denominator;
    Contact contact;
    contact.normal = edge.normal;
    contact.points.push_back({(pointA + u * s + pointB + v * t) * 0.5f, edge.depth});
    return contact;
  }

  Contact contact;
  if (face.first >= 0) {
    contact = faceContact(a, axesA, face.first, b, axesB, face.normal, margin);
  } else {
    contact = faceContact(b, axesB, face.second, a, axesA, -face.normal, margin);
    contact.normal = face.normal;
  }
  if (contact.points.empty()) {
    return std::nullopt;
  }
  return contact;
}

std::optional<Contact> flipped(std::optional<Contact> contact) {
  if (contact) {
    contact->normal = -contact->normal;
  }
  return contact;
}

} // namespace

std::optional<Contact> collide(const PlacedShape &a, const PlacedShape &b, float margin) {
  bool sphereA = a.shape.type == ShapeType::Sphere;
  bool sphereB = b.shape.type == ShapeType::Sphere;
  if (sphereA && sphereB) {
    return sphereSphere(a, b, margin);
  }
  if (sphereB) {
    return boxSphere(a, b, margin);
  }
  if (sphereA) {
    return flipped(boxSphere(b, a, margin));
  }
  return boxBox(a, b, margin);
}
