#include "core/ModelLoader.hpp"
#include "core/Primitives.hpp"

#include <doctest.h>
#include <glm/glm.hpp>

#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

namespace {

fs::path temporary(const std::string &name, const std::string &text) {
  fs::path path = fs::temp_directory_path() / ("engine3d_" + name);
  std::ofstream(path, std::ios::binary) << text;
  return path;
}

// Every triangle has to face the same way as its normals, or it would be drawn inside out.
void checkWinding(const MeshData &mesh) {
  REQUIRE(mesh.indices.size() % 3 == 0);
  for (size_t i = 0; i < mesh.indices.size(); i += 3) {
    const Vertex &a = mesh.vertices.at(mesh.indices[i]);
    const Vertex &b = mesh.vertices.at(mesh.indices[i + 1]);
    const Vertex &c = mesh.vertices.at(mesh.indices[i + 2]);
    glm::vec3 face = glm::cross(b.position - a.position, c.position - a.position);
    CHECK(glm::length(face) > 0.0f);
    CHECK(glm::dot(face, a.normal + b.normal + c.normal) > 0.0f);
    CHECK(glm::length(a.normal) == doctest::Approx(1.0f));
    CHECK(std::abs(glm::dot(a.normal, glm::vec3(a.tangent))) < 1e-3f);
  }
}

} // namespace

TEST_CASE("shapes have the right size and face outwards") {
  for (const std::string &name : primitives::names()) {
    CAPTURE(name);
    ModelData model = primitives::model(name);
    checkWinding(model.parts.at(0).mesh);
    Bounds bounds = model.bounds();
    CHECK(bounds.max.x == doctest::Approx(0.5f));
    CHECK(bounds.min.z == doctest::Approx(-0.5f));
    CHECK(bounds.max.y == doctest::Approx(name == "plane" ? 0.0f : 0.5f));
  }
  CHECK_THROWS(primitives::model("teapot"));
}

TEST_CASE("OBJ with quads, negative indices and materials") {
  temporary("box.mtl", "newmtl shiny red\nKd 1 0 0\nNs 200\n");
  fs::path path = temporary("box.obj", "mtllib engine3d_box.mtl\n"
                                       "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\n"
                                       "vt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\n"
                                       "f 1/1 2/2 3/3 4/4\n"
                                       "usemtl shiny red\r\n"
                                       "f -4 -2 -1\n");
  ModelData model = loadModel(path);
  REQUIRE(model.parts.size() == 2);
  CHECK(model.parts[0].mesh.indices.size() == 6);
  CHECK(model.parts[0].mesh.vertices.size() == 4);
  CHECK(model.parts[0].mesh.vertices[0].normal.z == doctest::Approx(1.0f));
  const MaterialData &material = model.materials.at(model.parts[1].material);
  CHECK(material.color.g == 0.0f);
  CHECK(material.roughness < 0.2f);
}

TEST_CASE("broken files are reported, not loaded") {
  CHECK_THROWS_WITH_AS(loadModel(temporary("bad.obj", "v 0 0 0\nf 1 2 3\n")), doctest::Contains("line 2"),
                       std::runtime_error);
  CHECK_THROWS_AS(loadModel(temporary("empty.obj", "")), std::runtime_error);
  CHECK_THROWS_AS(loadModel(temporary("bad.glb", "not a model")), std::runtime_error);
  CHECK_THROWS_AS(loadModel("missing.glb"), std::runtime_error);
  CHECK_THROWS_AS(loadModel("model.fbx"), std::runtime_error);
  CHECK_THROWS_AS(loadImage(temporary("bad.png", "not a picture")), std::runtime_error);
}

TEST_CASE("models that come with the engine can be read") {
  int count = 0;
  for (const auto &entry : fs::directory_iterator(fs::path(ENGINE_ASSETS_DIR) / "models")) {
    CAPTURE(entry.path().string());
    ModelData model = loadModel(entry.path());
    for (const ModelPart &part : model.parts) {
      checkWinding(part.mesh);
      CHECK(part.material < static_cast<int>(model.materials.size()));
    }
    ++count;
  }
  CHECK(count > 0);
}
