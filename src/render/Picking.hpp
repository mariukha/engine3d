#pragma once

#include "core/Scene.hpp"
#include "render/Assets.hpp"

// The object that a ray hits first, tested against its triangles. 0 if there is none.
// `distance` gets the length of the ray, if somebody asks for it.
EntityId pickEntity(const Scene &scene, Assets &assets, const glm::vec3 &origin, const glm::vec3 &direction,
                    float *distance = nullptr);
