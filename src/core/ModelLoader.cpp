#include "core/ModelLoader.hpp"

#include <cgltf.h>
#include <glm/gtc/type_ptr.hpp>
#include <json.hpp>
#include <stb_image.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <tuple>

namespace fs = std::filesystem;

namespace {

ImageData takeImage(stbi_uc *pixels, int width, int height, const std::string &name) {
  if (!pixels) {
    throw std::runtime_error("Cannot read image " + name + ": " + stbi_failure_reason());
  }
  ImageData image;
  image.width = width;
  image.height = height;
  image.pixels.assign(pixels, pixels + static_cast<size_t>(width) * height * 4);
  stbi_image_free(pixels);
  return image;
}

ImageData decodeImage(const unsigned char *bytes, size_t size, const std::string &name) {
  int width = 0, height = 0, channels = 0;
  stbi_uc *pixels = stbi_load_from_memory(bytes, static_cast<int>(size), &width, &height, &channels, 4);
  return takeImage(pixels, width, height, name);
}

// ---------------------------------------------------------------- glTF

class GltfReader {
public:
  explicit GltfReader(const fs::path &path) : path(path) {
    cgltf_options options{};
    cgltf_data *raw = nullptr;
    if (cgltf_parse_file(&options, path.string().c_str(), &raw) != cgltf_result_success) {
      throw std::runtime_error("Cannot read " + path.string() + ": not a glTF file");
    }
    data.reset(raw);
    if (cgltf_load_buffers(&options, raw, path.string().c_str()) != cgltf_result_success ||
        cgltf_validate(raw) != cgltf_result_success) {
      throw std::runtime_error("Cannot read " + path.string() + ": damaged or missing data");
    }
  }

  ModelData read() {
    for (size_t i = 0; i < data->materials_count; ++i) {
      model.materials.push_back(readMaterial(data->materials[i]));
    }
    model.materials.emplace_back(); // for parts without a material

    if (data->scene) {
      for (size_t i = 0; i < data->scene->nodes_count; ++i) {
        readNode(*data->scene->nodes[i]);
      }
    } else {
      for (size_t i = 0; i < data->nodes_count; ++i) {
        if (!data->nodes[i].parent) {
          readNode(data->nodes[i]);
        }
      }
    }
    if (model.parts.empty()) {
      throw std::runtime_error(path.string() + " has no triangles");
    }
    return std::move(model);
  }

private:
  struct Free {
    void operator()(cgltf_data *d) const { cgltf_free(d); }
  };

  int readImage(const cgltf_texture_view &view) {
    if (!view.texture || !view.texture->image) {
      return -1;
    }
    const cgltf_image *image = view.texture->image;
    auto known = images.find(image);
    if (known != images.end()) {
      return known->second;
    }
    ImageData decoded;
    if (image->buffer_view) {
      decoded =
          decodeImage(cgltf_buffer_view_data(image->buffer_view), image->buffer_view->size, path.string());
    } else if (image->uri && std::strncmp(image->uri, "data:", 5) != 0) {
      std::string uri = image->uri;
      cgltf_decode_uri(uri.data());
      decoded = loadImage(path.parent_path() / uri.c_str());
    } else {
      return -1; // images written into the JSON as base64 are rare, so they are skipped
    }
    int index = static_cast<int>(model.images.size());
    model.images.push_back(std::move(decoded));
    images[image] = index;
    return index;
  }

  MaterialData readMaterial(const cgltf_material &source) {
    MaterialData material;
    if (source.has_pbr_metallic_roughness) {
      const auto &pbr = source.pbr_metallic_roughness;
      material.color = glm::make_vec4(pbr.base_color_factor);
      material.metallic = pbr.metallic_factor;
      material.roughness = pbr.roughness_factor;
      material.colorImage = readImage(pbr.base_color_texture);
      material.surfaceImage = readImage(pbr.metallic_roughness_texture);
    }
    material.normalImage = readImage(source.normal_texture);
    material.emission = glm::make_vec3(source.emissive_factor);
    if (source.has_emissive_strength) {
      material.emission *= source.emissive_strength.emissive_strength;
    }
    return material;
  }

  void readNode(const cgltf_node &node) {
    if (node.mesh) {
      glm::mat4 matrix(1.0f);
      cgltf_node_transform_world(&node, glm::value_ptr(matrix));
      for (size_t i = 0; i < node.mesh->primitives_count; ++i) {
        readPrimitive(node.mesh->primitives[i], matrix);
      }
    }
    for (size_t i = 0; i < node.children_count; ++i) {
      readNode(*node.children[i]);
    }
  }

  void readPrimitive(const cgltf_primitive &primitive, const glm::mat4 &matrix) {
    if (primitive.type != cgltf_primitive_type_triangles) {
      return;
    }
    const cgltf_accessor *positions = nullptr, *normals = nullptr, *uvs = nullptr, *colors = nullptr,
                         *sway = nullptr;
    for (size_t i = 0; i < primitive.attributes_count; ++i) {
      const cgltf_attribute &attribute = primitive.attributes[i];
      if (attribute.type == cgltf_attribute_type_position) {
        positions = attribute.data;
      } else if (attribute.type == cgltf_attribute_type_normal) {
        normals = attribute.data;
      } else if (attribute.type == cgltf_attribute_type_texcoord && attribute.index == 0) {
        uvs = attribute.data;
      } else if (attribute.type == cgltf_attribute_type_color && attribute.index == 0) {
        colors = attribute.data;
      } else if (attribute.name && std::strcmp(attribute.name, "_SWAY") == 0) {
        sway = attribute.data; // our own addition, other programs ignore it
      }
    }
    if (!positions) {
      return;
    }

    ModelPart part;
    MeshData &mesh = part.mesh;
    glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(matrix)));
    mesh.vertices.resize(positions->count);
    for (size_t i = 0; i < positions->count; ++i) {
      Vertex &vertex = mesh.vertices[i];
      cgltf_accessor_read_float(positions, i, glm::value_ptr(vertex.position), 3);
      vertex.position = glm::vec3(matrix * glm::vec4(vertex.position, 1.0f));
      if (normals) {
        cgltf_accessor_read_float(normals, i, glm::value_ptr(vertex.normal), 3);
        vertex.normal = glm::normalize(normalMatrix * vertex.normal);
      }
      if (uvs) {
        cgltf_accessor_read_float(uvs, i, glm::value_ptr(vertex.uv), 2);
      }
      if (colors) {
        cgltf_accessor_read_float(colors, i, glm::value_ptr(vertex.color), 3);
      }
      vertex.color.w = 0.0f;
      if (sway) {
        cgltf_accessor_read_float(sway, i, &vertex.color.w, 1);
      }
    }
    size_t count = primitive.indices ? primitive.indices->count : positions->count;
    mesh.indices.resize(count);
    for (size_t i = 0; i < count; ++i) {
      mesh.indices[i] =
          static_cast<std::uint32_t>(primitive.indices ? cgltf_accessor_read_index(primitive.indices, i) : i);
    }
    if (glm::determinant(glm::mat3(matrix)) < 0.0f) {
      // A mirrored node turns its triangles inside out.
      for (size_t i = 0; i + 2 < count; i += 3) {
        std::swap(mesh.indices[i + 1], mesh.indices[i + 2]);
      }
    }
    if (!normals) {
      computeNormals(mesh);
    }
    computeTangents(mesh);
    part.material = primitive.material ? static_cast<int>(primitive.material - data->materials)
                                       : static_cast<int>(model.materials.size()) - 1;
    model.parts.push_back(std::move(part));
  }

  fs::path path;
  std::unique_ptr<cgltf_data, Free> data;
  std::map<const cgltf_image *, int> images;
  ModelData model;
};

// ---------------------------------------------------------------- OBJ

std::string restOfLine(std::istream &line) {
  std::string rest;
  std::getline(line >> std::ws, rest);
  while (!rest.empty() && std::isspace(static_cast<unsigned char>(rest.back()))) {
    rest.pop_back();
  }
  return rest;
}

class ObjReader {
public:
  explicit ObjReader(const fs::path &path) : path(path) {}

  ModelData read() {
    std::ifstream file(path);
    if (!file) {
      throw std::runtime_error("Cannot open " + path.string());
    }
    model.materials.emplace_back();
    std::string text;
    while (std::getline(file, text)) {
      ++lineNumber;
      std::istringstream line(text);
      std::string keyword;
      line >> keyword;
      if (keyword == "v") {
        glm::vec3 v(0.0f);
        line >> v.x >> v.y >> v.z;
        positions.push_back(v);
      } else if (keyword == "vn") {
        glm::vec3 v(0.0f);
        line >> v.x >> v.y >> v.z;
        normals.push_back(v);
      } else if (keyword == "vt") {
        glm::vec2 v(0.0f);
        line >> v.x >> v.y;
        uvs.push_back({v.x, 1.0f - v.y});
      } else if (keyword == "f") {
        readFace(line);
      } else if (keyword == "usemtl") {
        auto found = materialNames.find(restOfLine(line));
        material = found == materialNames.end() ? 0 : found->second;
      } else if (keyword == "mtllib") {
        readMaterials(path.parent_path() / restOfLine(line));
      }
    }
    for (auto &[index, builder] : builders) {
      if (builder.needsNormals) {
        computeNormals(builder.mesh);
      }
      computeTangents(builder.mesh);
      model.parts.push_back({std::move(builder.mesh), index});
    }
    if (model.parts.empty()) {
      throw std::runtime_error(path.string() + " has no triangles");
    }
    return std::move(model);
  }

private:
  struct Builder {
    MeshData mesh;
    std::map<std::tuple<int, int, int>, std::uint32_t> known;
    bool needsNormals = false;
  };

  // OBJ counts from 1, and negative numbers count back from the newest element.
  int resolve(int index, size_t count) const {
    int resolved = index < 0 ? static_cast<int>(count) + index : index - 1;
    if (index == 0 || resolved < 0 || resolved >= static_cast<int>(count)) {
      throw std::runtime_error(path.string() + ", line " + std::to_string(lineNumber) +
                               ": face uses a vertex that does not exist");
    }
    return resolved;
  }

  void readFace(std::istringstream &line) {
    Builder &builder = builders[material];
    std::vector<std::uint32_t> corners;
    std::string corner;
    while (line >> corner) {
      int index[3] = {0, 0, 0};
      std::istringstream parts(corner);
      std::string part;
      for (int i = 0; i < 3 && std::getline(parts, part, '/'); ++i) {
        index[i] = std::atoi(part.c_str());
      }
      int v = resolve(index[0], positions.size());
      int t = index[1] ? resolve(index[1], uvs.size()) : -1;
      int n = index[2] ? resolve(index[2], normals.size()) : -1;
      builder.needsNormals |= n < 0;

      auto [entry, isNew] =
          builder.known.try_emplace({v, t, n}, static_cast<std::uint32_t>(builder.mesh.vertices.size()));
      if (isNew) {
        Vertex vertex;
        vertex.position = positions[v];
        if (t >= 0) {
          vertex.uv = uvs[t];
        }
        if (n >= 0) {
          vertex.normal = glm::normalize(normals[n]);
        }
        builder.mesh.vertices.push_back(vertex);
      }
      corners.push_back(entry->second);
    }
    for (size_t i = 2; i < corners.size(); ++i) {
      builder.mesh.indices.insert(builder.mesh.indices.end(), {corners[0], corners[i - 1], corners[i]});
    }
  }

  void readMaterials(const fs::path &file) {
    std::ifstream stream(file);
    std::string text;
    MaterialData *current = nullptr;
    while (std::getline(stream, text)) {
      std::istringstream line(text);
      std::string keyword;
      line >> keyword;
      if (keyword == "newmtl") {
        materialNames[restOfLine(line)] = static_cast<int>(model.materials.size());
        current = &model.materials.emplace_back();
      } else if (!current) {
        continue;
      } else if (keyword == "Kd") {
        line >> current->color.r >> current->color.g >> current->color.b;
      } else if (keyword == "Ke") {
        line >> current->emission.r >> current->emission.g >> current->emission.b;
      } else if (keyword == "Ns") {
        float shininess = 0.0f;
        line >> shininess;
        current->roughness = std::sqrt(2.0f / (shininess + 2.0f));
      } else if (keyword == "Pr") {
        line >> current->roughness;
      } else if (keyword == "Pm") {
        line >> current->metallic;
      } else if (keyword == "map_Kd") {
        current->colorImage = static_cast<int>(model.images.size());
        model.images.push_back(loadImage(file.parent_path() / restOfLine(line)));
      }
    }
  }

  fs::path path;
  int lineNumber = 0;
  int material = 0;
  std::vector<glm::vec3> positions;
  std::vector<glm::vec3> normals;
  std::vector<glm::vec2> uvs;
  std::map<std::string, int> materialNames;
  std::map<int, Builder> builders;
  ModelData model;
};

} // namespace

ImageData loadImage(const fs::path &path) {
  int width = 0, height = 0, channels = 0;
  stbi_uc *pixels = stbi_load(path.string().c_str(), &width, &height, &channels, 4);
  return takeImage(pixels, width, height, path.string());
}

ModelData loadModel(const fs::path &path) {
  std::string extension = path.extension().string();
  std::transform(extension.begin(), extension.end(), extension.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  if (extension == ".obj") {
    return ObjReader(path).read();
  }
  if (extension == ".gltf" || extension == ".glb") {
    return GltfReader(path).read();
  }
  throw std::runtime_error("Unknown model format: " + path.filename().string());
}

Collider loadCollider(const fs::path &modelPath) {
  fs::path path = modelPath;
  path.replace_extension(".shapes.json");
  Collider collider;
  std::ifstream file(path);
  if (!file) {
    return collider;
  }
  try {
    for (const auto &entry : nlohmann::json::parse(file)) {
      Shape shape;
      for (int i = 0; i < 3; ++i) {
        shape.offset[i] = entry.at("offset").at(static_cast<size_t>(i)).get<float>();
        shape.halfSize[i] = entry.at("size").at(static_cast<size_t>(i)).get<float>() * 0.5f;
      }
      if (entry.value("body", false)) {
        collider.body = shape;
      } else {
        collider.parts.push_back(shape);
      }
    }
  } catch (const nlohmann::json::exception &error) {
    throw std::runtime_error(path.string() + ": " + error.what());
  }
  return collider;
}
