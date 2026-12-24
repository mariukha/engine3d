#include "core/Water.hpp"

#include <glm/gtc/constants.hpp>

#include <cmath>

std::array<Wave, WAVE_COUNT> wavesOf(const WaterSettings &water) {
  struct Shape {
    float length;
    float share;
    float turn; // degrees away from the main direction
  };
  constexpr std::array<Shape, WAVE_COUNT> shapes = {{{31.0f, 0.38f, 0.0f},
                                                     {19.0f, 0.25f, 34.0f},
                                                     {12.7f, 0.17f, -27.0f},
                                                     {7.9f, 0.1f, 61.0f},
                                                     {5.3f, 0.06f, -48.0f},
                                                     {3.4f, 0.04f, 15.0f}}};
  float main = std::atan2(water.direction.y, water.direction.x);
  std::array<Wave, WAVE_COUNT> waves;
  for (int i = 0; i < WAVE_COUNT; ++i) {
    float number = glm::two_pi<float>() / shapes[i].length;
    float angle = main + glm::radians(shapes[i].turn);
    waves[i].direction = glm::vec2(std::cos(angle), std::sin(angle)) * number;
    waves[i].height = water.waves * shapes[i].share;
    waves[i].speed = std::sqrt(9.81f * number); // long waves are faster, as on the sea
  }
  return waves;
}

float waterHeight(const WaterSettings &water, const glm::vec2 &place, float time) {
  float height = water.level;
  for (const Wave &wave : wavesOf(water)) {
    height += wave.height * std::sin(glm::dot(wave.direction, place) - wave.speed * time);
  }
  return height;
}
