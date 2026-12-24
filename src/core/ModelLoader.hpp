#pragma once

#include "core/ModelData.hpp"
#include "core/Physics.hpp"

#include <filesystem>

// Reads .gltf, .glb and .obj (with its .mtl). Throws std::runtime_error with a readable reason.
ModelData loadModel(const std::filesystem::path &path);

// Collision boxes of a model, from "name.shapes.json" next to it. Without the file it is empty,
// and the model collides as one box or ball.
struct Collider {
  std::optional<Shape> body; // floats, and decides how heavy the model is to turn
  std::vector<Shape> parts;  // what others collide with
};
Collider loadCollider(const std::filesystem::path &modelPath);

ImageData loadImage(const std::filesystem::path &path);
