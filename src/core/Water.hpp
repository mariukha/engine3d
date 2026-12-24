#pragma once

#include <glm/glm.hpp>

#include <array>

struct WaterSettings {
  float level = 0.0f;
  float waves = 0.35f; // height of the waves in metres, 0 for a calm surface
  glm::vec2 direction{0.8f, 0.6f};
  glm::vec3 color{0.05f, 0.27f, 0.32f};
  float clarity = 4.0f; // how many metres one can see down
};

// A sum of sines. The graphics card draws the same sum, so things float on what is seen.
struct Wave {
  glm::vec2 direction{1.0f, 0.0f}; // times the wave number
  float height = 0.0f;
  float speed = 0.0f; // radians per second
};

constexpr int WAVE_COUNT = 6;
std::array<Wave, WAVE_COUNT> wavesOf(const WaterSettings &water);

float waterHeight(const WaterSettings &water, const glm::vec2 &place, float time);
