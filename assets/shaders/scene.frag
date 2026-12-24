#include "sky.glsl"
#include "light.glsl"

in vec3 worldPosition;
in vec3 worldNormal;
in vec4 worldTangent;
in vec3 localPosition;
in vec3 localNormal;
in vec3 paint;
in vec2 uv;
out vec4 result;

uniform vec4 baseColor;
uniform float metallic;
uniform float roughness;
uniform vec3 emission;
uniform sampler2D colorTexture;
uniform sampler2D normalTexture;
uniform sampler2D surfaceTexture;
uniform sampler2D occlusion;
uniform bool hasNormalTexture;
uniform float tiling;
uniform mat3 normalMatrix;
uniform vec2 screenSize;
uniform float ambient;
uniform float fog;
uniform float waterLevel;

// Seen from three sides and blended, a texture needs no coordinates in the model.
vec3 sideWeights() {
  vec3 weight = pow(abs(normalize(localNormal)), vec3(6.0));
  return weight / (weight.x + weight.y + weight.z);
}

vec4 readColor() {
  if (tiling <= 0.0) {
    return texture(colorTexture, uv);
  }
  vec3 weight = sideWeights();
  vec3 p = localPosition * tiling;
  vec4 color = texture(colorTexture, p.zy) * weight.x + texture(colorTexture, p.xz) * weight.y +
               texture(colorTexture, p.xy) * weight.z;
  // Large soft spots hide that the picture repeats.
  float spots = layeredNoise(worldPosition.xz * 0.23 + worldPosition.y * 0.2, 3);
  return vec4(color.rgb * (0.78 + spots * 0.5), color.a);
}

vec3 readNormal() {
  vec3 n = normalize(worldNormal);
  if (!hasNormalTexture) {
    return n;
  }
  if (tiling > 0.0) {
    vec3 weight = sideWeights();
    vec3 p = localPosition * tiling;
    vec2 x = texture(normalTexture, p.zy).xy * 2.0 - 1.0;
    vec2 y = texture(normalTexture, p.xz).xy * 2.0 - 1.0;
    vec2 z = texture(normalTexture, p.xy).xy * 2.0 - 1.0;
    vec3 bumps = vec3(0.0, x.y, x.x) * weight.x + vec3(y.x, 0.0, y.y) * weight.y + vec3(z.x, z.y, 0.0) * weight.z;
    return normalize(normalMatrix * (normalize(localNormal) + bumps));
  }
  vec3 t = normalize(worldTangent.xyz - n * dot(n, worldTangent.xyz));
  vec3 b = cross(n, t) * worldTangent.w;
  return normalize(mat3(t, b, n) * (texture(normalTexture, uv).xyz * 2.0 - 1.0));
}

// Cook-Torrance: how much light from one direction goes towards the camera.
vec3 reflectLight(vec3 light, vec3 l, vec3 v, vec3 n, vec3 albedo, vec3 f0, float rough, float metal) {
  float nl = dot(n, l);
  if (nl <= 0.0) {
    return vec3(0.0);
  }
  vec3 h = normalize(l + v);
  float nh = clamp(dot(n, h), 0.0, 1.0);
  float nv = max(dot(n, v), 0.001);
  float a = rough * rough;
  float a2 = a * a;
  float d = nh * nh * (a2 - 1.0) + 1.0;
  float distribution = a2 / (PI * d * d);
  float k = (rough + 1.0) * (rough + 1.0) / 8.0;
  float visibility = 1.0 / ((nl * (1.0 - k) + k) * (nv * (1.0 - k) + k) * 4.0);
  vec3 fresnel = f0 + (1.0 - f0) * pow(clamp(1.0 - dot(h, v), 0.0, 1.0), 5.0);
  vec3 diffuse = (1.0 - fresnel) * (1.0 - metal) * albedo / PI;
  return (diffuse + distribution * visibility * fresnel) * light * nl;
}

void main() {
  vec3 color = baseColor.rgb * readColor().rgb * paint;
  vec2 surface = texture(surfaceTexture, uv).gb;
  float rough = clamp(roughness * surface.x, 0.05, 1.0);
  float metal = clamp(metallic * surface.y, 0.0, 1.0);

  // Just above the water everything is wet: darker and smoother.
  float wet = 1.0 - smoothstep(waterLevel + 0.1, waterLevel + 0.55, worldPosition.y);
  color *= mix(1.0, 0.55, wet);
  rough = mix(rough, min(rough, 0.35), wet);

  vec3 n = readNormal();
  vec3 v = normalize(cameraPosition - worldPosition);
  vec3 f0 = mix(vec3(0.04), color, metal);
  float open = texture(occlusion, gl_FragCoord.xy / screenSize).r;

  vec3 light = vec3(0.0);
  if (dot(n, toSun) > 0.0) {
    light += reflectLight(sunLight * sunVisibility(worldPosition, normalize(worldNormal)), toSun, v, n, color,
                          f0, rough, metal);
  }
  for (int i = 0; i < lightCount; ++i) {
    light += reflectLight(lightColors[i] * lampStrength(i, worldPosition),
                          normalize(lightPositions[i].xyz - worldPosition), v, n, color, f0, rough, metal);
  }
  light *= mix(1.0, open, 0.35); // corners are a little darker even in direct light

  // The sky lights everything: evenly for the matt part, as a blurred mirror for the shiny part.
  float nv = max(dot(n, v), 0.0);
  vec3 fresnel = f0 + (max(vec3(1.0 - rough), f0) - f0) * pow(clamp(1.0 - nv, 0.0, 1.0), 5.0);
  vec3 direction = reflect(-v, n);
  vec3 mirrored = rough < 0.3 ? mix(skyWithClouds(direction, 3), skyLight(direction, rough), rough / 0.3)
                              : skyLight(direction, rough);
  light += ambient * open * ((1.0 - fresnel) * (1.0 - metal) * color * skyLight(n, 1.0) * 0.6 +
                             fresnel * mirrored * (1.0 - 0.5 * rough));
  light += emission * paint;
  light = min(light, vec3(200.0)); // brighter spots would not fit into the picture
  result = vec4(withFog(light, cameraPosition, worldPosition, fog), 1.0);
}
