#include "core/Scene.hpp"

#include <json.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>

using Json = nlohmann::ordered_json;

namespace {

// Floats written as they are would fill the file with digits like 0.30000001192092896.
double rounded(float value) {
  double result = std::round(static_cast<double>(value) * 10000.0) / 10000.0;
  return result == 0.0 ? 0.0 : result; // no "-0.0"
}

Json write(const glm::vec3 &v) {
  return Json::array({rounded(v.x), rounded(v.y), rounded(v.z)});
}

glm::vec3 readVec3(const Json &json, const char *name, const glm::vec3 &fallback) {
  if (!json.contains(name)) {
    return fallback;
  }
  const Json &v = json.at(name);
  if (!v.is_array() || v.size() != 3) {
    throw std::runtime_error(std::string(name) + " needs three numbers");
  }
  return {v[0].get<float>(), v[1].get<float>(), v[2].get<float>()};
}

template <typename T> T readChoice(const Json &json, const char *name, T fallback,
                                   std::initializer_list<std::pair<const char *, T>> choices) {
  if (!json.contains(name)) {
    return fallback;
  }
  std::string text = json.at(name).get<std::string>();
  for (const auto &[label, value] : choices) {
    if (text == label) {
      return value;
    }
  }
  throw std::runtime_error(std::string(name) + " cannot be \"" + text + "\"");
}

Json writeEntity(const Entity &entity) {
  Json json;
  json["name"] = entity.name;
  if (!entity.tag.empty()) {
    json["tag"] = entity.tag;
  }
  if (!entity.model.empty()) {
    json["model"] = entity.model;
  }
  json["position"] = write(entity.transform.position);
  glm::vec3 angles = glm::degrees(glm::eulerAngles(entity.transform.rotation));
  if (glm::length(angles) > 1e-4f) {
    json["rotation"] = write(angles);
  }
  if (entity.transform.scale != glm::vec3(1.0f)) {
    json["scale"] = write(entity.transform.scale);
  }
  if (entity.turning != glm::vec3(0.0f)) {
    json["turning"] = write(entity.turning);
  }
  if (const auto &m = entity.material) {
    Json &out = json["material"];
    out["color"] = write(m->color);
    out["roughness"] = rounded(m->roughness);
    out["metallic"] = rounded(m->metallic);
    if (m->emission != glm::vec3(0.0f)) {
      out["emission"] = write(m->emission);
    }
    if (!m->texture.empty()) {
      out["texture"] = m->texture;
      out["tiling"] = rounded(m->tiling);
    }
  }
  if (const auto &p = entity.physics) {
    Json &out = json["physics"];
    out["type"] = p->type == BodyType::Static      ? "static"
                  : p->type == BodyType::Kinematic ? "kinematic"
                                                   : "dynamic";
    out["shape"] = p->shape == ShapeType::Box ? "box" : "sphere";
    if (p->type == BodyType::Dynamic) {
      out["mass"] = rounded(p->mass);
    }
    out["friction"] = rounded(p->friction);
    out["bounce"] = rounded(p->bounce);
    if (p->type == BodyType::Dynamic) {
      out["draft"] = rounded(p->draft);
    }
    if (p->sensor) {
      out["sensor"] = true;
    }
  }
  if (const auto &l = entity.light) {
    json["light"] = {
        {"color", write(l->color)}, {"intensity", rounded(l->intensity)}, {"range", rounded(l->range)}};
  }
  if (const auto &m = entity.mover) {
    json["mover"] = {{"offset", write(m->offset)}, {"seconds", rounded(m->seconds)}};
  }
  return json;
}

Entity readEntity(const Json &json) {
  Entity entity;
  entity.name = json.value("name", "Object");
  entity.tag = json.value("tag", "");
  entity.model = json.value("model", "");
  entity.transform.position = readVec3(json, "position", glm::vec3(0.0f));
  entity.transform.rotation = glm::quat(glm::radians(readVec3(json, "rotation", glm::vec3(0.0f))));
  entity.transform.scale = readVec3(json, "scale", glm::vec3(1.0f));
  entity.turning = readVec3(json, "turning", glm::vec3(0.0f));
  if (json.contains("material")) {
    const Json &in = json.at("material");
    MaterialSettings &m = entity.material.emplace();
    m.color = readVec3(in, "color", m.color);
    m.roughness = in.value("roughness", m.roughness);
    m.metallic = in.value("metallic", m.metallic);
    m.emission = readVec3(in, "emission", m.emission);
    m.texture = in.value("texture", m.texture);
    m.tiling = in.value("tiling", m.tiling);
  }
  if (json.contains("physics")) {
    const Json &in = json.at("physics");
    PhysicsSettings &p = entity.physics.emplace();
    p.type = readChoice(
        in, "type", p.type,
        {{"static", BodyType::Static}, {"kinematic", BodyType::Kinematic}, {"dynamic", BodyType::Dynamic}});
    p.shape = readChoice(in, "shape", p.shape, {{"box", ShapeType::Box}, {"sphere", ShapeType::Sphere}});
    p.mass = in.value("mass", p.mass);
    p.friction = in.value("friction", p.friction);
    p.bounce = in.value("bounce", p.bounce);
    p.sensor = in.value("sensor", p.sensor);
    p.draft = in.value("draft", p.draft);
  }
  if (json.contains("light")) {
    const Json &in = json.at("light");
    LightSettings &l = entity.light.emplace();
    l.color = readVec3(in, "color", l.color);
    l.intensity = in.value("intensity", l.intensity);
    l.range = in.value("range", l.range);
  }
  if (json.contains("mover")) {
    const Json &in = json.at("mover");
    MoverSettings &m = entity.mover.emplace();
    m.offset = readVec3(in, "offset", m.offset);
    m.seconds = in.value("seconds", m.seconds);
  }
  return entity;
}

} // namespace

Entity &Scene::add(Entity entity) {
  entity.id = nextId++;
  list.push_back(std::move(entity));
  return list.back();
}

Entity &Scene::duplicate(EntityId id) {
  const Entity *source = find(id);
  if (!source) {
    throw std::invalid_argument("No such object");
  }
  return add(*source);
}

void Scene::remove(EntityId id) {
  list.erase(std::remove_if(list.begin(), list.end(), [id](const Entity &e) { return e.id == id; }),
             list.end());
}

Entity *Scene::find(EntityId id) {
  // Ids only grow, so the list is always sorted by them.
  auto it = std::lower_bound(list.begin(), list.end(), id,
                             [](const Entity &e, EntityId wanted) { return e.id < wanted; });
  return it != list.end() && it->id == id ? &*it : nullptr;
}

const Entity *Scene::find(EntityId id) const {
  return const_cast<Scene *>(this)->find(id);
}

Entity *Scene::findByTag(const std::string &tag) {
  auto it = std::find_if(list.begin(), list.end(), [&](const Entity &e) { return e.tag == tag; });
  return it != list.end() ? &*it : nullptr;
}

std::string Scene::toJson() const {
  Json json;
  const Environment &e = environment;
  json["environment"] = {{"sunDirection", write(e.sunDirection)},   {"sunColor", write(e.sunColor)},
                         {"sunIntensity", rounded(e.sunIntensity)}, {"skyColor", write(e.skyColor)},
                         {"horizonColor", write(e.horizonColor)},   {"groundColor", write(e.groundColor)},
                         {"ambient", rounded(e.ambient)},           {"fog", rounded(e.fog)},
                         {"exposure", rounded(e.exposure)}};
  json["environment"]["clouds"] = rounded(e.clouds);
  json["environment"]["wind"] = rounded(e.wind);
  if (e.water) {
    json["environment"]["water"] = {
        {"level", rounded(e.water->level)},
        {"waves", rounded(e.water->waves)},
        {"direction", Json::array({rounded(e.water->direction.x), rounded(e.water->direction.y)})},
        {"color", write(e.water->color)},
        {"clarity", rounded(e.water->clarity)}};
  }
  json["objects"] = Json::array();
  for (const Entity &entity : list) {
    json["objects"].push_back(writeEntity(entity));
  }
  return json.dump(1) + "\n";
}

Scene Scene::fromJson(const std::string &text) {
  try {
    Json json = Json::parse(text);
    Scene scene;
    if (json.contains("environment")) {
      const Json &in = json.at("environment");
      Environment &e = scene.environment;
      e.sunDirection = readVec3(in, "sunDirection", e.sunDirection);
      e.sunColor = readVec3(in, "sunColor", e.sunColor);
      e.sunIntensity = in.value("sunIntensity", e.sunIntensity);
      e.skyColor = readVec3(in, "skyColor", e.skyColor);
      e.horizonColor = readVec3(in, "horizonColor", e.horizonColor);
      e.groundColor = readVec3(in, "groundColor", e.groundColor);
      e.ambient = in.value("ambient", e.ambient);
      e.fog = in.value("fog", e.fog);
      e.exposure = in.value("exposure", e.exposure);
      e.clouds = in.value("clouds", e.clouds);
      e.wind = in.value("wind", e.wind);
      if (in.contains("water")) {
        const Json &water = in.at("water");
        WaterSettings &w = e.water.emplace();
        w.level = water.value("level", w.level);
        w.waves = water.value("waves", w.waves);
        if (water.contains("direction")) {
          w.direction = {water.at("direction").at(0).get<float>(), water.at("direction").at(1).get<float>()};
        }
        w.color = readVec3(water, "color", w.color);
        w.clarity = water.value("clarity", w.clarity);
      }
    }
    for (const Json &entity : json.at("objects")) {
      scene.add(readEntity(entity));
    }
    return scene;
  } catch (const Json::exception &error) {
    throw std::runtime_error(std::string("Not a scene: ") + error.what());
  }
}

void Scene::save(const std::filesystem::path &path) const {
  // Written next to the old file first, so a full disk cannot destroy it.
  std::filesystem::path temporary = path;
  temporary += ".tmp";
  {
    std::ofstream file(temporary, std::ios::binary);
    file << toJson();
    if (!file.flush()) {
      throw std::runtime_error("Cannot write " + path.string());
    }
  }
  std::filesystem::rename(temporary, path);
}

Scene Scene::load(const std::filesystem::path &path) {
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    throw std::runtime_error("Cannot open " + path.string());
  }
  std::ostringstream text;
  text << file.rdbuf();
  try {
    return fromJson(text.str());
  } catch (const std::runtime_error &error) {
    throw std::runtime_error(path.string() + ": " + error.what());
  }
}
