in vec2 uv;
out vec4 result;

uniform sampler2D source;
uniform bool first;

vec3 read(vec2 offset) {
  vec3 color = min(texture(source, uv + offset / vec2(textureSize(source, 0))).rgb, vec3(30.0));
  if (first) {
    // Only what is brighter than white glows.
    float brightness = max(color.r, max(color.g, color.b));
    color *= max(brightness - 1.0, 0.0) / max(brightness, 0.0001);
  }
  return color;
}

void main() {
  vec3 color = read(vec2(0.0)) * 0.25;
  color += (read(vec2(-1, -1)) + read(vec2(1, -1)) + read(vec2(-1, 1)) + read(vec2(1, 1))) * 0.125;
  color += (read(vec2(-2, 0)) + read(vec2(2, 0)) + read(vec2(0, -2)) + read(vec2(0, 2))) * 0.0625;
  result = vec4(color, 1.0);
}
