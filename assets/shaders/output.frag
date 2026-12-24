in vec2 uv;
out vec4 result;

uniform sampler2D source;
uniform sampler2D bloom;
uniform float exposure;

// ACES film curve, fitted by Stephen Hill: bright colours fade to white as on film.
vec3 filmCurve(vec3 color) {
  const mat3 before = mat3(0.59719, 0.07600, 0.02840, 0.35458, 0.90834, 0.13383, 0.04823, 0.01566, 0.83777);
  const mat3 after = mat3(1.60475, -0.10208, -0.00327, -0.53108, 1.10813, -0.07276, -0.07367, -0.00605, 1.07602);
  color = before * color;
  color = (color * (color + 0.0245786) - 0.000090537) / (color * (0.983729 * color + 0.4329510) + 0.238081);
  return clamp(after * color, 0.0, 1.0);
}

void main() {
  vec3 color = texture(source, uv).rgb + texture(bloom, uv).rgb * 0.3;
  vec2 middle = uv - 0.5;
  color *= 1.0 - dot(middle, middle) * 0.45; // corners a little darker, like a real lens
  color = filmCurve(color * exposure * 1.45);
  color = mix(color * 12.92, 1.055 * pow(color, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, color));
  // A little noise hides the bands in smooth gradients.
  float noise = fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453);
  result = vec4(color + (noise - 0.5) / 255.0, 1.0);
}
