in vec2 uv;
out vec4 result;

uniform sampler2D source;
uniform sampler2D depthTexture;
uniform mat4 inverseProjection;

float depthAt(vec2 place) {
  vec4 p = inverseProjection * vec4(0.0, 0.0, texture(depthTexture, place).r * 2.0 - 1.0, 1.0);
  return -p.z / p.w;
}

void main() {
  vec2 texel = 1.0 / vec2(textureSize(source, 0));
  float middle = depthAt(uv);
  float sum = 0.0;
  float weights = 0.0;
  for (int x = -2; x <= 2; ++x) {
    for (int y = -2; y <= 2; ++y) {
      vec2 place = uv + vec2(x, y) * texel;
      float weight = 1.0 / (0.02 + abs(depthAt(place) - middle) / middle * 12.0);
      sum += texture(source, place).r * weight;
      weights += weight;
    }
  }
  result = vec4(vec3(sum / weights), 1.0);
}
