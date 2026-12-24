#pragma once

#include "core/Simulation.hpp"
#include "render/GlObject.hpp"

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// Colours are stored brightened for the screen, other data as plain numbers.
GlTexture uploadTexture(const ImageData &image, bool isColor);

struct GpuMesh {
  GlVertexArray vertexArray;
  GlBuffer vertices;
  GlBuffer indices;
  GLsizei indexCount = 0;
  int material = 0;

  explicit GpuMesh(const ModelPart &part);
  void draw() const;
};

struct GpuModel {
  std::vector<GpuMesh> meshes;
  std::vector<MaterialData> materials;
  std::vector<GlTexture> textures; // in the order of ModelData::images
  Bounds bounds;
  ModelData data; // stays for picking objects with the mouse

  explicit GpuModel(ModelData source);
};

// Loads each file once. A broken file is reported once and shown as a pink cube.
class Assets {
public:
  // `folder` belongs to the project. What is not there is looked for in the engine's own folder.
  explicit Assets(std::filesystem::path folder);

  const GpuModel &model(const std::string &name);
  // For the physics. An object without a model is a cube of one metre.
  Simulation::ModelShape shape(const std::string &name);
  GLuint texture(const std::string &name);
  // "wood.jpg" has its bumps in "wood_normal.jpg", if there is one.
  GLuint normalsFor(const std::string &name);
  GLuint white() const { return whiteTexture; }
  GLuint flatNormal() const { return flatNormalTexture; }
  const std::filesystem::path &folder() const { return root; }
  static std::filesystem::path engineFolder() { return ENGINE_ASSETS_DIR; }

  // Names that can be used in a scene.
  std::vector<std::string> modelNames() const;
  std::vector<std::string> textureNames() const;

private:
  std::filesystem::path find(const std::string &kind, const std::string &name) const;

  std::filesystem::path root;
  std::unordered_map<std::string, std::unique_ptr<GpuModel>> models;
  std::unordered_map<std::string, Collider> colliders;
  std::unordered_map<std::string, GlTexture> textures;
  std::unordered_map<std::string, GlTexture> normals;
  GlTexture whiteTexture;
  GlTexture flatNormalTexture;
};
