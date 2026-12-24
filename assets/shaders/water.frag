#include "sky.glsl"
#include "light.glsl"
#include "waves.glsl"

in vec3 worldPosition;
in float height;
out vec4 result;

uniform sampler2D sceneColor; // what was drawn before the water
uniform sampler2D sceneDepth;
uniform mat4 viewProjection;
uniform mat4 inverseViewProjection;
uniform vec2 screenSize;
uniform vec3 waterColor;
uniform float clarity;
uniform float waveSize;
uniform float ambient;
uniform float fog;
uniform int foamCount;
uniform vec4 foamSpots[40]; // place, radius, strength

uniform int hullCount;
uniform mat4 hullMatrices[8];
uniform vec4 hullShapes[8]; // half width, half length, where it becomes pointed

bool isInsideHull(vec3 position) {
  for (int i = 0; i < hullCount; ++i) {
    vec3 p = (hullMatrices[i] * vec4(position, 1.0)).xyz;
    vec4 shape = hullShapes[i];
    float along = 0.5 - 0.5 * p.z / shape.y;
    float narrow = 1.0 - pow(clamp((along - shape.z) / (1.0 - shape.z), 0.0, 1.0), 2.3);
    if (p.y > -0.2 && along > 0.0 && along < 1.0 && abs(p.x) < shape.x * narrow) {
      return true;
    }
  }
  return false;
}

vec3 worldAt(vec2 place, float depth) {
  vec4 p = inverseViewProjection * vec4(vec3(place, depth) * 2.0 - 1.0, 1.0);
  return p.xyz / p.w;
}

// Small ripples that are too fine for the shape of the surface.
vec2 ripples(vec2 p) {
  vec2 a = p * 1.1 + vec2(0.55, 0.3) * waveTime;
  vec2 b = p * 2.3 - vec2(0.32, 0.6) * waveTime;
  const float e = 0.08;
  float at = layeredNoise(a, 3);
  float bt = layeredNoise(b, 2);
  return vec2(layeredNoise(a + vec2(e, 0), 3) - at + (layeredNoise(b + vec2(e, 0), 2) - bt) * 0.6,
              layeredNoise(a + vec2(0, e), 3) - at + (layeredNoise(b + vec2(0, e), 2) - bt) * 0.6) / e;
}

// Follows the mirrored ray over the finished picture. Returns how sure the hit is.
float traceReflection(vec3 start, vec3 direction, out vec3 color) {
  color = vec3(0.0);
  float walked = 0.05;
  float stride = 0.3;
  for (int i = 0; i < 34; ++i) {
    float before = walked;
    walked += stride;
    stride *= 1.13;
    vec4 clip = viewProjection * vec4(start + direction * walked, 1.0);
    vec3 place = clip.xyz / clip.w * 0.5 + 0.5;
    if (clip.w <= 0.0 || any(lessThan(place.xy, vec2(0.0))) || any(greaterThan(place.xy, vec2(1.0)))) {
      return 0.0;
    }
    float depth = texture(sceneDepth, place.xy).r;
    if (depth < place.z && depth < 1.0) {
      // Half steps back and forth find the exact spot.
      float low = before;
      float high = walked;
      for (int k = 0; k < 6; ++k) {
        float middle = (low + high) * 0.5;
        clip = viewProjection * vec4(start + direction * middle, 1.0);
        place = clip.xyz / clip.w * 0.5 + 0.5;
        if (texture(sceneDepth, place.xy).r < place.z) {
          high = middle;
        } else {
          low = middle;
        }
      }
      vec3 found = worldAt(place.xy, texture(sceneDepth, place.xy).r);
      float miss = distance(found, start + direction * high) / (0.25 + high * 0.05);
      if (miss < 1.0) { // or the ray went behind something
        color = texture(sceneColor, place.xy).rgb;
        vec2 edge = smoothstep(vec2(0.0), vec2(0.12), place.xy) * smoothstep(vec2(0.0), vec2(0.12), 1.0 - place.xy);
        return edge.x * edge.y * smoothstep(1.0, 0.6, miss);
      }
    }
  }
  return 0.0;
}

void main() {
  if (isInsideHull(worldPosition)) {
    discard;
  }
  vec2 screen = gl_FragCoord.xy / screenSize;
  vec3 v = normalize(cameraPosition - worldPosition);
  float away = distance(cameraPosition, worldPosition);

  float calm = 1.0 / (1.0 + away * 0.018);
  vec2 slope = waveSlope(worldPosition.xz) * mix(0.35, 1.0, calm) +
               ripples(worldPosition.xz) * (0.05 + min(waveSize, 0.8) * 0.13) * calm;
  vec3 n = normalize(vec3(-slope.x, 1.0, -slope.y));
  if (dot(n, v) < 0.02) {
    n = normalize(n + v * (0.02 - dot(n, v)));
  }

  // Looking down: the ground through the water, bent by the ripples.
  float straightDepth = texture(sceneDepth, screen).r;
  float below = distance(worldAt(screen, straightDepth), worldPosition);
  vec2 bent = screen - n.xz * min(below, 1.5) * 0.09 / max(1.0, away * 0.12);
  float depth = texture(sceneDepth, bent).r;
  vec3 ground = worldAt(bent, depth);
  if (dot(ground - worldPosition, -v) < 0.0) { // something above the water, not under it
    bent = screen;
    ground = worldAt(screen, straightDepth);
  }
  float through = min(distance(ground, worldPosition), 200.0);
  vec3 clear = exp(-through / clarity * (vec3(1.15) - waterColor * 1.4));
  float sunny = sunVisibility(worldPosition, vec3(0, 1, 0));
  vec3 skyAbove = skyLight(vec3(0, 1, 0), 1.0) * ambient;
  vec3 deep = waterColor * (skyAbove * 0.55 + sunLight * max(toSun.y, 0.0) * 0.13 * mix(0.4, 1.0, sunny));
  // Light shines through the thin tops of the waves.
  float crest = smoothstep(0.1, 0.9, height / max(waveSize, 0.05));
  deep += waterColor * vec3(0.8, 1.3, 1.1) * sunLight * crest * waveSize * 0.16 * sunny *
          pow(max(dot(-v, toSun) * 0.5 + 0.5, 0.0), 2.0);
  vec3 under = mix(deep, texture(sceneColor, bent).rgb, clear);

  // Looking along the surface: a mirror.
  vec3 direction = reflect(-v, n);
  direction.y = abs(direction.y);
  vec3 mirrored = skyWithClouds(direction, 3) * mix(0.6, 1.0, min(ambient, 1.0));
  vec3 found;
  float sure = traceReflection(worldPosition, direction, found);
  mirrored = mix(mirrored, found, sure);
  float fresnel = 0.02 + 0.98 * pow(clamp(1.0 - dot(n, v), 0.0, 1.0), 5.0);
  vec3 color = mix(under, mirrored, fresnel);

  // Sparkles of the sun and the lamps.
  // The finest ripples only show there: they break a bright spot into many points.
  vec2 fine = ripples(worldPosition.xz * 3.7 + 11.0) * (0.1 + min(waveSize, 0.8) * 0.12) * calm;
  vec3 sparkling = normalize(n + vec3(-fine.x, 0.0, -fine.y));
  vec3 h = normalize(toSun + v);
  color += sunLight * sunny * pow(max(dot(sparkling, h), 0.0), mix(180.0, 900.0, calm)) * mix(1.6, 1.7, calm);
  for (int i = 0; i < lightCount; ++i) {
    vec3 to = normalize(lightPositions[i].xyz - worldPosition);
    float sheen = pow(max(dot(sparkling, normalize(to + v)), 0.0), 140.0) * 2.5 + 0.012;
    color += lightColors[i] * lampStrength(i, worldPosition) * sheen;
  }

  // Foam where the water is shallow and on steep waves.
  float shore = distance(worldAt(screen, straightDepth), worldPosition) * max(v.y, 0.25);
  float bubbles = layeredNoise(worldPosition.xz * 2.6 + slope * 0.8 - vec2(0.12, 0.2) * waveTime, 4);
  float lap = sin(waveTime * 1.1 - shore * 5.0) * 0.5 + 0.5;
  float foam = smoothstep(0.34, 0.02, shore) * smoothstep(0.4, 0.72, bubbles + lap * 0.2);
  foam += smoothstep(0.75, 1.0, height / max(waveSize, 0.05)) * smoothstep(0.35, 0.9, waveSize) *
          smoothstep(0.45, 0.7, bubbles);
  float churned = 0.0;
  for (int i = 0; i < foamCount; ++i) {
    vec2 to = worldPosition.xz - foamSpots[i].xy;
    float near = 1.0 - dot(to, to) / (foamSpots[i].z * foamSpots[i].z);
    if (near > 0.0) {
      churned = max(churned, near * foamSpots[i].w);
    }
  }
  foam += smoothstep(0.95, 1.35, churned + bubbles * 1.05) + churned * 0.1;
  vec3 foamLight = vec3(0.85) * (skyAbove * 0.6 + sunLight * max(toSun.y, 0.0) * 0.3 * sunny);
  color = mix(color, foamLight, clamp(foam, 0.0, 1.0) * 0.85);

  color = min(color, vec3(200.0));
  result = vec4(withFog(color, cameraPosition, worldPosition, fog), 1.0);
}
