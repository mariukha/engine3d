const int WAVES = 6;
uniform vec4 waves[WAVES]; // direction times wave number, height, speed
uniform float waveTime;

float waveHeight(vec2 place) {
  float height = 0.0;
  for (int i = 0; i < WAVES; ++i) {
    height += waves[i].z * sin(dot(waves[i].xy, place) - waves[i].w * waveTime);
  }
  return height;
}

vec2 waveSlope(vec2 place) {
  vec2 slope = vec2(0.0);
  for (int i = 0; i < WAVES; ++i) {
    slope += waves[i].xy * waves[i].z * cos(dot(waves[i].xy, place) - waves[i].w * waveTime);
  }
  return slope;
}
