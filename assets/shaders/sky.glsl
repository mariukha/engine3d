#include "noise.glsl"

uniform vec3 skyColor;
uniform vec3 horizonColor;
uniform vec3 groundColor;
uniform vec3 toSun;
uniform vec3 sunLight;
uniform float clouds;
uniform float time;
uniform float wind;

// Light that comes from a direction. `blur` from 0 to 1 mixes neighbouring directions.
vec3 skyLight(vec3 direction, float blur) {
  float height = direction.y;
  float width = mix(0.12, 0.7, blur);
  vec3 above = mix(horizonColor, skyColor, pow(clamp(height, 0.0, 1.0), mix(0.55, 1.0, blur)) * (1.0 - blur * 0.5));
  // The side of the sun is warmer.
  float side = pow(max(dot(normalize(direction + vec3(0, 0.001, 0)), toSun), 0.0), 3.0);
  above += sunLight * 0.035 * side * (1.0 - clamp(height, 0.0, 1.0));
  return mix(groundColor, above, smoothstep(-width, width, height));
}

float cloudAt(vec2 p, int layers) {
  float shape = layeredNoise(p, layers) + layeredNoise(p * 0.31 + 7.0, 2) * 0.45;
  return smoothstep(1.02 - clouds * 0.75, 1.34 - clouds * 0.7, shape * 1.12);
}

vec3 skyWithClouds(vec3 direction, int layers) {
  vec3 color = skyLight(direction, 0.0);
  if (direction.y > 0.01 && clouds > 0.0) {
    vec2 place = direction.xz / (direction.y + 0.14) * 1.35 + vec2(0.012, 0.007) * time * (0.3 + wind);
    float density = cloudAt(place, layers);
    if (density > 0.0) {
      // Thinner towards the sun means that light comes through.
      float shade = cloudAt(place + toSun.xz / (toSun.y + 0.25) * 0.16, max(layers - 1, 1));
      vec3 bright = sunLight * 0.42 + horizonColor * 0.55;
      vec3 dark = mix(skyColor, horizonColor, 0.6) * 0.85 + sunLight * 0.06;
      vec3 cloud = mix(bright, dark, shade * 0.85);
      color = mix(color, cloud, density * smoothstep(0.01, 0.16, direction.y) * 0.92);
    }
  }
  return color;
}

vec3 withFog(vec3 color, vec3 from, vec3 to, float strength) {
  float haze = 1.0 - exp(-distance(from, to) * strength);
  vec3 direction = normalize(to - from);
  return mix(color, skyLight(vec3(direction.x, abs(direction.y) * 0.3 + 0.03, direction.z), 0.4), haze);
}
