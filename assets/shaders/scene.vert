#include "wind.glsl"

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 textureUv;
layout(location = 3) in vec4 tangent;
layout(location = 4) in vec4 vertexColor;

uniform mat4 model;
uniform mat3 normalMatrix;
uniform mat4 viewProjection;

out vec3 worldPosition;
out vec3 worldNormal;
out vec4 worldTangent;
out vec3 localPosition;
out vec3 localNormal;
out vec3 paint;
out vec2 uv;

void main() {
  worldPosition = bend((model * vec4(position, 1.0)).xyz, vertexColor.w);
  worldNormal = normalMatrix * normal;
  worldTangent = vec4(mat3(model) * tangent.xyz, tangent.w);
  // Without the turn but with the scale, so a tiled texture sticks to the object.
  localPosition = position * vec3(length(model[0].xyz), length(model[1].xyz), length(model[2].xyz));
  localNormal = normal;
  paint = vertexColor.rgb;
  uv = textureUv;
  gl_Position = viewProjection * vec4(worldPosition, 1.0);
}
