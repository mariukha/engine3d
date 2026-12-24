// How open to the sky each point is, guessed from the depth of its neighbours.
in vec2 uv;
out vec4 result;

uniform sampler2D depthTexture;
uniform mat4 projection;
uniform mat4 inverseProjection;

const int SAMPLES = 14;
const float RADIUS = 0.75; // metres

vec3 positionAt(vec2 place) {
  vec4 p = inverseProjection * vec4(vec3(place, texture(depthTexture, place).r) * 2.0 - 1.0, 1.0);
  return p.xyz / p.w;
}

void main() {
  if (texture(depthTexture, uv).r >= 1.0) {
    result = vec4(1.0);
    return;
  }
  vec3 position = positionAt(uv);
  vec2 texel = 1.0 / vec2(textureSize(depthTexture, 0));
  // The nearer neighbour on each side is more likely to be on the same surface.
  vec3 right = positionAt(uv + vec2(texel.x, 0)) - position;
  vec3 left = position - positionAt(uv - vec2(texel.x, 0));
  vec3 up = positionAt(uv + vec2(0, texel.y)) - position;
  vec3 down = position - positionAt(uv - vec2(0, texel.y));
  vec3 n = normalize(cross(abs(right.z) < abs(left.z) ? right : left, abs(up.z) < abs(down.z) ? up : down));

  float size = min(RADIUS * projection[1][1] * 0.5 / -position.z, 0.2);
  float aspect = texel.x / texel.y;
  float turn = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) * 6.2831853;
  float hidden = 0.0;
  for (int i = 0; i < SAMPLES; ++i) {
    float share = (float(i) + 0.5) / float(SAMPLES);
    float angle = turn + float(i) * 2.3999632;
    vec2 place = uv + vec2(cos(angle) * aspect, sin(angle)) * size * share;
    vec3 to = positionAt(place) - position;
    float far = dot(to, to);
    float above = dot(to, n) - 0.012 * -position.z * 0.12 - 0.01;
    hidden += max(above, 0.0) / (far + 0.02) * pow(max(1.0 - far / (RADIUS * RADIUS), 0.0), 2.0) * RADIUS;
  }
  result = vec4(vec3(pow(clamp(1.0 - hidden * 3.2 / float(SAMPLES), 0.0, 1.0), 1.4)), 1.0);
}
