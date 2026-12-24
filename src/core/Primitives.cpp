#include "core/Primitives.hpp"

#include <cmath>
#include <glm/gtc/constants.hpp>
#include <stdexcept>

namespace {

void addTriangle(MeshData &mesh, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
  mesh.indices.insert(mesh.indices.end(), {a, b, c});
}

// A rectangle around `center`; `right` and `up` go from the centre to the edges.
void addQuad(MeshData &mesh, glm::vec3 center, glm::vec3 right, glm::vec3 up) {
  auto first = static_cast<std::uint32_t>(mesh.vertices.size());
  glm::vec3 normal = glm::normalize(glm::cross(right, up));
  mesh.vertices.push_back({center - right - up, normal, {0, 1}});
  mesh.vertices.push_back({center + right - up, normal, {1, 1}});
  mesh.vertices.push_back({center + right + up, normal, {1, 0}});
  mesh.vertices.push_back({center - right + up, normal, {0, 0}});
  addTriangle(mesh, first, first + 1, first + 2);
  addTriangle(mesh, first, first + 2, first + 3);
}

void addDisc(MeshData &mesh, float y, float side, int segments) {
  auto center = static_cast<std::uint32_t>(mesh.vertices.size());
  glm::vec3 normal(0.0f, side, 0.0f);
  mesh.vertices.push_back({{0.0f, y, 0.0f}, normal, {0.5f, 0.5f}});
  for (int i = 0; i <= segments; ++i) {
    float angle = glm::two_pi<float>() * i / segments;
    glm::vec2 point(std::cos(angle), std::sin(angle));
    mesh.vertices.push_back({{point.x * 0.5f, y, point.y * 0.5f}, normal, point * 0.5f + 0.5f});
  }
  for (int i = 1; i <= segments; ++i) {
    if (side > 0.0f) {
      addTriangle(mesh, center, center + i + 1, center + i);
    } else {
      addTriangle(mesh, center, center + i, center + i + 1);
    }
  }
}

} // namespace

namespace primitives {

MeshData cube() {
  MeshData mesh;
  const float h = 0.5f;
  addQuad(mesh, {0, 0, h}, {h, 0, 0}, {0, h, 0});
  addQuad(mesh, {0, 0, -h}, {-h, 0, 0}, {0, h, 0});
  addQuad(mesh, {h, 0, 0}, {0, 0, -h}, {0, h, 0});
  addQuad(mesh, {-h, 0, 0}, {0, 0, h}, {0, h, 0});
  addQuad(mesh, {0, h, 0}, {h, 0, 0}, {0, 0, -h});
  addQuad(mesh, {0, -h, 0}, {h, 0, 0}, {0, 0, h});
  computeTangents(mesh);
  return mesh;
}

MeshData plane() {
  MeshData mesh;
  addQuad(mesh, {0, 0, 0}, {0.5f, 0, 0}, {0, 0, -0.5f});
  computeTangents(mesh);
  return mesh;
}

MeshData sphere(int segments, int rings) {
  MeshData mesh;
  for (int ring = 0; ring <= rings; ++ring) {
    float v = static_cast<float>(ring) / rings;
    float polar = glm::pi<float>() * v;
    for (int segment = 0; segment <= segments; ++segment) {
      float u = static_cast<float>(segment) / segments;
      float around = glm::two_pi<float>() * u;
      glm::vec3 normal(std::sin(polar) * std::sin(around), std::cos(polar),
                       std::sin(polar) * std::cos(around));
      mesh.vertices.push_back({normal * 0.5f, normal, {u, v}});
    }
  }
  std::uint32_t row = segments + 1;
  for (int ring = 0; ring < rings; ++ring) {
    for (int segment = 0; segment < segments; ++segment) {
      std::uint32_t a = ring * row + segment;
      if (ring > 0) {
        addTriangle(mesh, a, a + row, a + 1);
      }
      if (ring < rings - 1) {
        addTriangle(mesh, a + 1, a + row, a + row + 1);
      }
    }
  }
  computeTangents(mesh);
  return mesh;
}

MeshData cylinder(int segments) {
  MeshData mesh;
  for (int i = 0; i <= segments; ++i) {
    float u = static_cast<float>(i) / segments;
    float angle = glm::two_pi<float>() * u;
    glm::vec3 normal(std::sin(angle), 0.0f, std::cos(angle));
    mesh.vertices.push_back({normal * 0.5f + glm::vec3(0, 0.5f, 0), normal, {u, 0}});
    mesh.vertices.push_back({normal * 0.5f - glm::vec3(0, 0.5f, 0), normal, {u, 1}});
  }
  for (int i = 0; i < segments; ++i) {
    std::uint32_t a = i * 2;
    addTriangle(mesh, a, a + 1, a + 2);
    addTriangle(mesh, a + 2, a + 1, a + 3);
  }
  addDisc(mesh, 0.5f, 1.0f, segments);
  addDisc(mesh, -0.5f, -1.0f, segments);
  computeTangents(mesh);
  return mesh;
}

MeshData pyramid() {
  MeshData mesh;
  const glm::vec3 top(0.0f, 0.5f, 0.0f);
  const glm::vec3 base[4] = {
      {-0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f, -0.5f}};
  for (int i = 0; i < 4; ++i) {
    glm::vec3 a = base[i];
    glm::vec3 b = base[(i + 1) % 4];
    glm::vec3 normal = glm::normalize(glm::cross(b - a, top - a));
    auto first = static_cast<std::uint32_t>(mesh.vertices.size());
    mesh.vertices.push_back({a, normal, {0, 1}});
    mesh.vertices.push_back({b, normal, {1, 1}});
    mesh.vertices.push_back({top, normal, {0.5f, 0}});
    addTriangle(mesh, first, first + 1, first + 2);
  }
  addQuad(mesh, {0, -0.5f, 0}, {0.5f, 0, 0}, {0, 0, 0.5f});
  computeTangents(mesh);
  return mesh;
}

const std::vector<std::string> &names() {
  static const std::vector<std::string> all = {"cube", "sphere", "cylinder", "pyramid", "plane"};
  return all;
}

ModelData model(const std::string &name) {
  ModelData data;
  data.materials.emplace_back();
  data.parts.emplace_back();
  MeshData &mesh = data.parts.back().mesh;
  if (name == "cube") {
    mesh = cube();
  } else if (name == "sphere") {
    mesh = sphere();
  } else if (name == "cylinder") {
    mesh = cylinder();
  } else if (name == "pyramid") {
    mesh = pyramid();
  } else if (name == "plane") {
    mesh = plane();
  } else {
    throw std::invalid_argument("Unknown shape: " + name);
  }
  return data;
}

} // namespace primitives
