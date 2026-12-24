uniform float windTime;
uniform float windStrength;

// Leaves and grass bend in gusts that travel over the land.
vec3 bend(vec3 world, float amount) {
  if (amount <= 0.0) {
    return world;
  }
  float gust = sin(dot(world.xz, vec2(0.35, 0.22)) - windTime * 1.3) * 0.5 + 0.7;
  float flutter = sin(windTime * 4.1 + dot(world, vec3(2.3, 1.7, 1.9))) * 0.35;
  float push = (gust + flutter) * windStrength * amount * 0.35;
  return world + vec3(0.85, -0.18, 0.5) * push;
}
