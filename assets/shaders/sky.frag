#include "sky.glsl"

in vec2 uv;
out vec4 result;

uniform mat4 inverseViewProjection;
uniform vec3 cameraPosition;

void main() {
  vec4 far = inverseViewProjection * vec4(uv * 2.0 - 1.0, 1.0, 1.0);
  vec3 direction = normalize(far.xyz / far.w - cameraPosition);
  float towardsSun = max(dot(direction, toSun), 0.0);
  vec3 color = skyWithClouds(direction, 6);
  if (direction.y > -0.02) {
    color += sunLight * (smoothstep(0.99955, 0.9998, towardsSun) * 6.0 +
                                   pow(towardsSun, 350.0) * 0.25 + pow(towardsSun, 12.0) * 0.04);
  }
  result = vec4(color, 1.0);
}
