const float PI = 3.14159265;
const int CASCADES = 3;
const int MAX_LIGHTS = 16;

uniform vec3 cameraPosition;
uniform vec3 cameraForward;

uniform sampler2DArrayShadow shadowMap;
uniform mat4 shadowMatrices[CASCADES];
uniform float cascadeEnds[CASCADES];
uniform float cascadeTexels[CASCADES]; // size of one shadow pixel in metres

uniform int lightCount;
uniform vec4 lightPositions[MAX_LIGHTS]; // w is the range
uniform vec3 lightColors[MAX_LIGHTS];

const vec2 DISC[12] = vec2[](vec2(-0.326, -0.406), vec2(-0.840, -0.074), vec2(-0.696, 0.457),
                             vec2(-0.203, 0.621), vec2(0.962, -0.195), vec2(0.473, -0.480),
                             vec2(0.519, 0.767), vec2(0.185, -0.893), vec2(0.507, 0.064),
                             vec2(0.896, 0.412), vec2(-0.322, -0.933), vec2(-0.792, -0.598));

float shadowIn(int cascade, vec3 position, vec3 normal) {
  // Moved along the normal, a surface does not cast a shadow on itself.
  float slope = 1.0 - clamp(dot(normal, toSun), 0.0, 1.0);
  vec3 shifted = position + normal * cascadeTexels[cascade] * (1.2 + 2.5 * slope);
  vec3 place = (shadowMatrices[cascade] * vec4(shifted, 1.0)).xyz * 0.5 + 0.5;
  float angle = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) * 2.0 * PI;
  mat2 turn = mat2(cos(angle), sin(angle), -sin(angle), cos(angle));
  float size = clamp(0.045 / cascadeTexels[cascade], 1.3, 4.0) / float(textureSize(shadowMap, 0).x);
  float lit = 0.0;
  for (int i = 0; i < 12; ++i) {
    lit += texture(shadowMap, vec4(place.xy + turn * DISC[i] * size, cascade, place.z - 0.0004));
  }
  return lit / 12.0;
}

float sunVisibility(vec3 position, vec3 normal) {
  float distance = dot(position - cameraPosition, cameraForward);
  int cascade = 0;
  while (cascade < CASCADES && distance > cascadeEnds[cascade]) {
    ++cascade;
  }
  if (cascade == CASCADES) {
    return 1.0;
  }
  float lit = shadowIn(cascade, position, normal);
  // The last part of each cascade fades into the next, so no line is seen between them.
  float fade = smoothstep(cascadeEnds[cascade] * 0.85, cascadeEnds[cascade], distance);
  if (fade > 0.0) {
    lit = mix(lit, cascade + 1 < CASCADES ? shadowIn(cascade + 1, position, normal) : 1.0, fade);
  }
  return lit;
}

float lampStrength(int i, vec3 position) {
  float distance = distance(lightPositions[i].xyz, position);
  float edge = clamp(1.0 - pow(distance / lightPositions[i].w, 4.0), 0.0, 1.0);
  return edge * edge / (distance * distance + 0.1);
}
