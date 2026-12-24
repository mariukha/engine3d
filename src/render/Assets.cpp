#include "render/Assets.hpp"

#include "core/ModelLoader.hpp"
#include "core/Primitives.hpp"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace {

ImageData onePixel(unsigned char r, unsigned char g, unsigned char b) {
  return {1, 1, {r, g, b, 255}};
}

ModelData errorModel() {
  ModelData data = primitives::model("cube");
  data.materials[0].color = {1.0f, 0.0f, 0.7f, 1.0f};
  return data;
}

std::vector<std::string> filesIn(const std::vector<fs::path> &folders,
                                 std::initializer_list<const char *> extensions) {
  std::vector<std::string> names;
  for (const fs::path &folder : folders) {
    std::error_code ignored;
    for (const auto &entry : fs::directory_iterator(folder, ignored)) {
      std::string extension = entry.path().extension().string();
      bool wanted =
          std::any_of(extensions.begin(), extensions.end(), [&](const char *e) { return extension == e; });
      bool isNormals = entry.path().stem().string().find("_normal") != std::string::npos;
      if (wanted && !isNormals) {
        names.push_back(entry.path().filename().string());
      }
    }
  }
  std::sort(names.begin(), names.end());
  names.erase(std::unique(names.begin(), names.end()), names.end());
  return names;
}

} // namespace

GlTexture uploadTexture(const ImageData &image, bool isColor) {
  auto texture = generate<GlTexture>(glGenTextures);
  glBindTexture(GL_TEXTURE_2D, texture);
  glTexImage2D(GL_TEXTURE_2D, 0, isColor ? GL_SRGB8_ALPHA8 : GL_RGBA8, image.width, image.height, 0, GL_RGBA,
               GL_UNSIGNED_BYTE, image.pixels.data());
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  return texture;
}

GpuMesh::GpuMesh(const ModelPart &part)
    : vertexArray(generate<GlVertexArray>(glGenVertexArrays)), vertices(generate<GlBuffer>(glGenBuffers)),
      indices(generate<GlBuffer>(glGenBuffers)), indexCount(static_cast<GLsizei>(part.mesh.indices.size())),
      material(part.material) {
  glBindVertexArray(vertexArray);
  glBindBuffer(GL_ARRAY_BUFFER, vertices);
  glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(part.mesh.vertices.size() * sizeof(Vertex)),
               part.mesh.vertices.data(), GL_STATIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indices);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               static_cast<GLsizeiptr>(part.mesh.indices.size() * sizeof(std::uint32_t)),
               part.mesh.indices.data(), GL_STATIC_DRAW);
  auto attribute = [](GLuint index, GLint size, size_t offset) {
    glEnableVertexAttribArray(index);
    glVertexAttribPointer(index, size, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void *>(offset));
  };
  attribute(0, 3, offsetof(Vertex, position));
  attribute(1, 3, offsetof(Vertex, normal));
  attribute(2, 2, offsetof(Vertex, uv));
  attribute(3, 4, offsetof(Vertex, tangent));
  attribute(4, 4, offsetof(Vertex, color));
  glBindVertexArray(0);
}

void GpuMesh::draw() const {
  glBindVertexArray(vertexArray);
  glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
}

GpuModel::GpuModel(ModelData source)
    : materials(source.materials), bounds(source.bounds()), data(std::move(source)) {
  for (const ModelPart &part : data.parts) {
    meshes.emplace_back(part);
  }
  for (size_t i = 0; i < data.images.size(); ++i) {
    bool isColor = std::any_of(materials.begin(), materials.end(),
                               [i](const MaterialData &m) { return m.colorImage == static_cast<int>(i); });
    textures.push_back(uploadTexture(data.images[i], isColor));
  }
  data.images.clear();
}

Assets::Assets(fs::path folder)
    : root(std::move(folder)), whiteTexture(uploadTexture(onePixel(255, 255, 255), false)),
      flatNormalTexture(uploadTexture(onePixel(128, 128, 255), false)) {}

fs::path Assets::find(const std::string &kind, const std::string &name) const {
  fs::path own = root / kind / name;
  std::error_code ignored;
  return fs::exists(own, ignored) ? own : engineFolder() / kind / name;
}

GLuint Assets::normalsFor(const std::string &name) {
  auto found = normals.find(name);
  if (found == normals.end()) {
    fs::path path(name);
    fs::path file = find("textures", path.stem().string() + "_normal" + path.extension().string());
    std::error_code ignored;
    GlTexture texture = fs::exists(file, ignored) ? uploadTexture(loadImage(file), false) : GlTexture();
    found = normals.emplace(name, std::move(texture)).first;
  }
  return found->second ? static_cast<GLuint>(found->second) : flatNormalTexture;
}

const GpuModel &Assets::model(const std::string &name) {
  auto found = models.find(name);
  if (found != models.end()) {
    return *found->second;
  }
  ModelData data;
  try {
    const auto &shapes = primitives::names();
    bool isShape = std::find(shapes.begin(), shapes.end(), name) != shapes.end();
    data = isShape ? primitives::model(name) : loadModel(find("models", name));
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    data = errorModel();
  }
  return *models.emplace(name, std::make_unique<GpuModel>(std::move(data))).first->second;
}

Simulation::ModelShape Assets::shape(const std::string &name) {
  if (name.empty()) {
    return {{glm::vec3(-0.5f), glm::vec3(0.5f)}, {}};
  }
  auto found = colliders.find(name);
  if (found == colliders.end()) {
    found = colliders.emplace(name, loadCollider(find("models", name))).first;
  }
  return {model(name).bounds, found->second};
}

GLuint Assets::texture(const std::string &name) {
  if (name.empty()) {
    return whiteTexture;
  }
  auto found = textures.find(name);
  if (found == textures.end()) {
    ImageData image = onePixel(255, 0, 180);
    try {
      image = loadImage(find("textures", name));
    } catch (const std::exception &error) {
      std::cerr << error.what() << '\n';
    }
    found = textures.emplace(name, uploadTexture(image, true)).first;
  }
  return found->second;
}

std::vector<std::string> Assets::modelNames() const {
  std::vector<std::string> names = primitives::names();
  for (std::string &file : filesIn({root / "models", engineFolder() / "models"}, {".glb", ".gltf", ".obj"})) {
    names.push_back(std::move(file));
  }
  return names;
}

std::vector<std::string> Assets::textureNames() const {
  return filesIn({root / "textures", engineFolder() / "textures"}, {".png", ".jpg", ".jpeg"});
}
