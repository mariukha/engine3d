// The floor of the editor: thin lines every metre and stronger ones every ten.
in vec2 uv;
out vec4 result;

uniform mat4 inverseViewProjection;
uniform vec3 cameraPosition;
uniform mat4 viewProjection;

float lines(vec2 place, float step) {
  vec2 p = place / step;
  vec2 width = fwidth(p);
  vec2 near = abs(fract(p - 0.5) - 0.5) / width;
  float visible = 1.0 - smoothstep(0.25, 0.6, max(width.x, width.y));
  return (1.0 - min(min(near.x, near.y), 1.0)) * visible;
}

void main() {
  vec4 far = inverseViewProjection * vec4(uv * 2.0 - 1.0, 1.0, 1.0);
  vec3 direction = normalize(far.xyz / far.w - cameraPosition);
  float distance = -cameraPosition.y / direction.y;
  vec3 place = cameraPosition + direction * distance;
  vec2 axis = abs(place.xz) / fwidth(place.xz);
  float strength = max(lines(place.xz, 1.0) * 0.22, lines(place.xz, 10.0) * 0.5);
  vec3 color = vec3(0.75);
  if (axis.y < 1.3) {
    color = vec3(0.8, 0.16, 0.14);
    strength = 0.85;
  } else if (axis.x < 1.3) {
    color = vec3(0.13, 0.32, 0.85);
    strength = 0.85;
  }
  strength *= exp(-distance * 0.022);
  if (distance <= 0.0 || strength < 0.004) {
    discard;
  }
  vec4 clip = viewProjection * vec4(place, 1.0);
  gl_FragDepth = clip.z / clip.w * 0.5 + 0.5;
  result = vec4(color, strength);
}
