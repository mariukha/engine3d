#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include <string>
#include <vector>

// Models as they come from a file or a generator, before they reach the graphics card.

struct Vertex {
  glm::vec3 position{0.0f};
  glm::vec3 normal{0.0f, 1.0f, 0.0f};
  glm::vec2 uv{0.0f};
  glm::vec4 tangent{1.0f, 0.0f, 0.0f, 1.0f}; // w is the direction of the bitangent
  glm::vec4 color{1.0f, 1.0f, 1.0f, 0.0f};   // w says how much the wind moves this point
};

struct Bounds {
  glm::vec3 min{0.0f};
  glm::vec3 max{0.0f};

  glm::vec3 center() const { return (min + max) * 0.5f; }
  glm::vec3 halfSize() const { return (max - min) * 0.5f; }
};

struct MeshData {
  std::vector<Vertex> vertices;
  std::vector<std::uint32_t> indices;
};

struct ImageData {
  int width = 0;
  int height = 0;
  std::vector<unsigned char> pixels; // RGBA, first row on top
};

struct MaterialData {
  glm::vec4 color{1.0f};
  float metallic = 0.0f;
  float roughness = 0.8f;
  glm::vec3 emission{0.0f};
  // Positions in ModelData::images, -1 for none.
  int colorImage = -1;
  int normalImage = -1;
  int surfaceImage = -1; // roughness in green, metallic in blue
};

struct ModelPart {
  MeshData mesh;
  int material = 0;
};

struct ModelData {
  std::vector<ModelPart> parts;
  std::vector<MaterialData> materials;
  std::vector<ImageData> images;

  Bounds bounds() const;
};

void computeNormals(MeshData &mesh);
void computeTangents(MeshData &mesh);
