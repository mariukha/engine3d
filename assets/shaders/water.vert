#include "waves.glsl"

layout(location = 0) in vec2 position;

uniform mat4 viewProjection;
uniform vec2 center;
uniform float waterLevel;
uniform float reach;

out vec3 worldPosition;
out float height;

void main() {
  vec2 place = position + center;
  // Far away the waves are smaller than the triangles, so the surface is flat there.
  height = waveHeight(place) * (1.0 - smoothstep(reach * 0.25, reach * 0.6, length(position)));
  worldPosition = vec3(place.x, waterLevel + height, place.y);
  gl_Position = viewProjection * vec4(worldPosition, 1.0);
}
