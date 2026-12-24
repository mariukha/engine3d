#pragma once

#include "core/ModelData.hpp"

// All of them fit in a cube from -0.5 to 0.5, so the scale of an object is its size.

namespace primitives {
MeshData cube();
MeshData sphere(int segments = 48, int rings = 24);
MeshData cylinder(int segments = 48);
MeshData pyramid();
MeshData plane();

const std::vector<std::string> &names();
// Throws std::invalid_argument for an unknown name.
ModelData model(const std::string &name);
} // namespace primitives
