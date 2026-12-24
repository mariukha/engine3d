#include "core/ModelData.hpp"

#include <cmath>
#include <limits>

Bounds ModelData::bounds() const {
  Bounds result{glm::vec3(std::numeric_limits<float>::max()),
                glm::vec3(std::numeric_limits<float>::lowest())};
  bool empty = true;
  for (const ModelPart &part : parts) {
    for (const Vertex &vertex : part.mesh.vertices) {
      result.min = glm::min(result.min, vertex.position);
      result.max = glm::max(result.max, vertex.position);
      empty = false;
    }
  }
  return empty ? Bounds{} : result;
}

void computeNormals(MeshData &mesh) {
  for (Vertex &vertex : mesh.vertices) {
    vertex.normal = glm::vec3(0.0f);
  }
  for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
    Vertex &a = mesh.vertices[mesh.indices[i]];
    Vertex &b = mesh.vertices[mesh.indices[i + 1]];
    Vertex &c = mesh.vertices[mesh.indices[i + 2]];
    // Not normalized, so larger triangles count for more.
    glm::vec3 normal = glm::cross(b.position - a.position, c.position - a.position);
    a.normal += normal;
    b.normal += normal;
    c.normal += normal;
  }
  for (Vertex &vertex : mesh.vertices) {
    float length = glm::length(vertex.normal);
    vertex.normal = length > 0.0f ? vertex.normal / length : glm::vec3(0.0f, 1.0f, 0.0f);
  }
}

void computeTangents(MeshData &mesh) {
  std::vector<glm::vec3> tangents(mesh.vertices.size(), glm::vec3(0.0f));
  std::vector<glm::vec3> bitangents(mesh.vertices.size(), glm::vec3(0.0f));
  for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
    const std::uint32_t corner[3] = {mesh.indices[i], mesh.indices[i + 1], mesh.indices[i + 2]};
    const Vertex &a = mesh.vertices[corner[0]];
    const Vertex &b = mesh.vertices[corner[1]];
    const Vertex &c = mesh.vertices[corner[2]];
    glm::vec3 edge1 = b.position - a.position;
    glm::vec3 edge2 = c.position - a.position;
    glm::vec2 uv1 = b.uv - a.uv;
    glm::vec2 uv2 = c.uv - a.uv;
    float determinant = uv1.x * uv2.y - uv2.x * uv1.y;
    if (std::abs(determinant) < 1e-12f) {
      continue;
    }
    glm::vec3 tangent = (edge1 * uv2.y - edge2 * uv1.y) / determinant;
    glm::vec3 bitangent = (edge2 * uv1.x - edge1 * uv2.x) / determinant;
    for (std::uint32_t index : corner) {
      tangents[index] += tangent;
      bitangents[index] += bitangent;
    }
  }
  for (size_t i = 0; i < mesh.vertices.size(); ++i) {
    Vertex &vertex = mesh.vertices[i];
    const glm::vec3 &n = vertex.normal;
    glm::vec3 tangent = tangents[i] - n * glm::dot(n, tangents[i]);
    if (glm::length(tangent) < 1e-6f) {
      tangent = glm::cross(n, std::abs(n.y) < 0.9f ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0));
    }
    tangent = glm::normalize(tangent);
    float side = glm::dot(glm::cross(n, tangent), bitangents[i]) < 0.0f ? -1.0f : 1.0f;
    vertex.tangent = glm::vec4(tangent, side);
  }
}
