in vec2 uv;
out vec4 result;

uniform sampler2D source;

void main() {
  vec2 texel = 1.0 / vec2(textureSize(source, 0));
  vec3 color = vec3(0.0);
  for (int x = -1; x <= 1; ++x) {
    for (int y = -1; y <= 1; ++y) {
      color += texture(source, uv + vec2(x, y) * texel).rgb * float((2 - abs(x)) * (2 - abs(y)));
    }
  }
  result = vec4(color / 16.0, 1.0);
}
