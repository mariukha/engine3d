#include "wind.glsl"

layout(location = 0) in vec3 position;
layout(location = 4) in vec4 vertexColor;

uniform mat4 model;
uniform mat4 viewProjection;

void main() { gl_Position = viewProjection * vec4(bend((model * vec4(position, 1.0)).xyz, vertexColor.w), 1.0); }
