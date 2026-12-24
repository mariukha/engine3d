#include "render/Renderer.hpp"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace {

glm::vec3 linear(const glm::vec3 &color) {
  return glm::pow(glm::max(color, 0.0f), glm::vec3(2.2f));
}

// The six sides of what a camera sees. Used to skip objects that are outside.
class Frustum {
public:
  explicit Frustum(const glm::mat4 &m) {
    glm::mat4 rows = glm::transpose(m);
    planes = {rows[3] + rows[0], rows[3] - rows[0], rows[3] + rows[1],
              rows[3] - rows[1], rows[3] + rows[2], rows[3] - rows[2]};
    for (glm::vec4 &plane : planes) {
      plane /= glm::length(glm::vec3(plane));
    }
  }
  bool sees(const glm::vec3 &center, float radius) const {
    return std::all_of(planes.begin(), planes.end(), [&](const glm::vec4 &plane) {
      return glm::dot(glm::vec3(plane), center) + plane.w > -radius;
    });
  }

private:
  std::array<glm::vec4, 6> planes;
};

void bindTexture(int unit, GLenum type, GLuint texture) {
  glActiveTexture(GL_TEXTURE0 + unit);
  glBindTexture(type, texture);
}

} // namespace

Renderer::Renderer(Assets &assets)
    : assets(assets), emptyArray(generate<GlVertexArray>(glGenVertexArrays)),
      shadowBuffer(generate<GlFramebuffer>(glGenFramebuffers)), shadowMap(generate<GlTexture>(glGenTextures)),
      shadowMatrices(CASCADES), cascadeEnds(CASCADES), cascadeTexels(CASCADES),
      lineArray(generate<GlVertexArray>(glGenVertexArrays)), lineBuffer(generate<GlBuffer>(glGenBuffers)) {
  std::filesystem::path shaders = assets.engineFolder() / "shaders";
  auto fullscreen = [&](const char *fragment) {
    return Shader(shaders / "fullscreen.vert", shaders / fragment);
  };
  sceneShader = Shader(shaders / "scene.vert", shaders / "scene.frag");
  depthShader = Shader(shaders / "depth.vert", shaders / "depth.frag");
  lineShader = Shader(shaders / "line.vert", shaders / "line.frag");
  skyShader = fullscreen("sky.frag");
  bloomDown = fullscreen("bloom_down.frag");
  bloomUp = fullscreen("bloom_up.frag");
  output = fullscreen("output.frag");
  occlusionShader = fullscreen("occlusion.frag");
  occlusionBlur = fullscreen("occlusion_blur.frag");
  gridShader = fullscreen("grid.frag");
  waterShader = Shader(shaders / "water.vert", shaders / "water.frag");
  buildWater();

  glBindTexture(GL_TEXTURE_2D_ARRAY, shadowMap);
  glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT32F, SHADOW_SIZE, SHADOW_SIZE, CASCADES, 0,
               GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
  const float lit[4] = {1.0f, 1.0f, 1.0f, 1.0f};
  glTexParameterfv(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BORDER_COLOR, lit);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);

  glBindVertexArray(lineArray);
  glBindBuffer(GL_ARRAY_BUFFER, lineBuffer);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(LineVertex), nullptr);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(LineVertex),
                        reinterpret_cast<const void *>(sizeof(glm::vec3)));
  glBindVertexArray(0);
}

// Rings around the camera, close together near it and further apart in the distance.
void Renderer::buildWater() {
  constexpr int RINGS = 190;
  constexpr int SECTORS = 160;
  std::vector<glm::vec2> points = {glm::vec2(0.0f)};
  std::vector<std::uint32_t> indices;
  float radius = 0.35f;
  for (int ring = 0; ring < RINGS; ++ring) {
    for (int sector = 0; sector < SECTORS; ++sector) {
      float angle = glm::two_pi<float>() * static_cast<float>(sector) / SECTORS;
      points.emplace_back(std::cos(angle) * radius, std::sin(angle) * radius);
    }
    radius += 0.35f + radius * 0.034f;
  }
  auto at = [](int ring, int sector) {
    return static_cast<std::uint32_t>(1 + ring * SECTORS + sector % SECTORS);
  };
  for (int sector = 0; sector < SECTORS; ++sector) {
    indices.insert(indices.end(), {0, at(0, sector + 1), at(0, sector)});
    for (int ring = 0; ring + 1 < RINGS; ++ring) {
      indices.insert(indices.end(), {at(ring, sector), at(ring, sector + 1), at(ring + 1, sector)});
      indices.insert(indices.end(), {at(ring + 1, sector), at(ring, sector + 1), at(ring + 1, sector + 1)});
    }
  }
  waterIndexCount = static_cast<GLsizei>(indices.size());
  waterArray = generate<GlVertexArray>(glGenVertexArrays);
  waterVertices = generate<GlBuffer>(glGenBuffers);
  waterIndices = generate<GlBuffer>(glGenBuffers);
  glBindVertexArray(waterArray);
  glBindBuffer(GL_ARRAY_BUFFER, waterVertices);
  glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(points.size() * sizeof(glm::vec2)), points.data(),
               GL_STATIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, waterIndices);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(std::uint32_t)),
               indices.data(), GL_STATIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), nullptr);
  glBindVertexArray(0);
}

Renderer::Target Renderer::createTarget(int width, int height, GLenum format) {
  Target target{generate<GlFramebuffer>(glGenFramebuffers), generate<GlTexture>(glGenTextures),
                std::max(width, 1), std::max(height, 1)};
  glBindTexture(GL_TEXTURE_2D, target.texture);
  glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(format), target.width, target.height, 0, GL_RGBA,
               GL_FLOAT, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target.texture, 0);
  return target;
}

void Renderer::resize(int newWidth, int newHeight) {
  if (newWidth == width && newHeight == height) {
    return;
  }
  width = newWidth;
  height = newHeight;

  GLint samples = 0;
  glGetIntegerv(GL_MAX_SAMPLES, &samples);
  samples = std::min(samples, 4);
  sceneBuffer = generate<GlFramebuffer>(glGenFramebuffers);
  sceneColor = generate<GlRenderbuffer>(glGenRenderbuffers);
  sceneDepth = generate<GlRenderbuffer>(glGenRenderbuffers);
  glBindFramebuffer(GL_FRAMEBUFFER, sceneBuffer);
  glBindRenderbuffer(GL_RENDERBUFFER, sceneColor);
  glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGBA16F, width, height);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, sceneColor);
  glBindRenderbuffer(GL_RENDERBUFFER, sceneDepth);
  glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH_COMPONENT32F, width, height);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, sceneDepth);
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    throw std::runtime_error("The graphics driver does not support the needed picture format");
  }

  auto depthTexture = [](int w, int h) {
    auto texture = generate<GlTexture>(glGenTextures);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, w, h, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, texture, 0);
    return texture;
  };
  resolved = createTarget(width, height);
  resolvedDepth = depthTexture(width, height);
  occlusionRaw = createTarget(width / 2, height / 2, GL_R8);
  occlusion = createTarget(width / 2, height / 2, GL_R8);
  smallDepthBuffer = generate<GlFramebuffer>(glGenFramebuffers);
  glBindFramebuffer(GL_FRAMEBUFFER, smallDepthBuffer);
  smallDepth = depthTexture(occlusion.width, occlusion.height);
  glDrawBuffer(GL_NONE);
  glReadBuffer(GL_NONE);
  bloomChain.clear();
  for (int level = 1; level <= BLOOM_LEVELS; ++level) {
    bloomChain.push_back(createTarget(width >> level, height >> level));
  }
}

void Renderer::draw(const Scene &scene, const Camera &camera, const glm::ivec2 &corner,
                    const glm::ivec2 &size) {
  if (size.x <= 0 || size.y <= 0) {
    lines.clear();
    return; // the window is minimized
  }
  resize(size.x, size.y);

  float aspect = static_cast<float>(width) / static_cast<float>(height);
  glm::vec3 sun = scene.environment.sunDirection;
  glm::vec3 toSun = glm::length(sun) > 1e-4f ? -glm::normalize(sun) : glm::vec3(0, 1, 0);
  glm::mat4 viewProjection = camera.projection(aspect) * camera.view();

  collect(scene);
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_CULL_FACE);
  glDisable(GL_BLEND);
  glDisable(GL_SCISSOR_TEST);
  drawShadows(scene, camera, aspect, toSun);
  findOcclusion(camera, viewProjection);

  glBindFramebuffer(GL_FRAMEBUFFER, sceneBuffer);
  glViewport(0, 0, width, height);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  drawObjects(scene, camera, viewProjection, toSun);
  if (scene.environment.water) {
    // The water needs to see what is under it and what it reflects.
    resolve(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawWater(scene, camera, viewProjection);
  }
  if (showGrid) {
    drawGrid(camera, viewProjection);
  }
  drawLines(viewProjection);
  resolve(GL_COLOR_BUFFER_BIT);

  glDisable(GL_DEPTH_TEST);
  glBindVertexArray(emptyArray);
  drawBloom();

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glViewport(corner.x, corner.y, width, height);
  output.use();
  output.set("source", 0);
  output.set("bloom", 1);
  output.set("exposure", scene.environment.exposure);
  bindTexture(0, GL_TEXTURE_2D, resolved.texture);
  bindTexture(1, GL_TEXTURE_2D, bloomChain[0].texture);
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glBindVertexArray(0);
  glActiveTexture(GL_TEXTURE0);
}

void Renderer::resolve(GLbitfield what) {
  glBindFramebuffer(GL_READ_FRAMEBUFFER, sceneBuffer);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, resolved.framebuffer);
  glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, what, GL_NEAREST);
  glBindFramebuffer(GL_FRAMEBUFFER, sceneBuffer);
}

void Renderer::findOcclusion(const Camera &camera, const glm::mat4 &viewProjection) {
  glBindFramebuffer(GL_FRAMEBUFFER, smallDepthBuffer);
  glViewport(0, 0, occlusion.width, occlusion.height);
  glClear(GL_DEPTH_BUFFER_BIT);
  depthShader.use();
  depthShader.set("viewProjection", viewProjection);
  Frustum frustum(viewProjection);
  for (const Item &item : items) {
    if (frustum.sees(item.center, item.radius)) {
      depthShader.set("model", item.matrix);
      for (const GpuMesh &mesh : item.model->meshes) {
        mesh.draw();
      }
    }
  }

  glm::mat4 projection = camera.projection(static_cast<float>(width) / static_cast<float>(height));
  glDisable(GL_DEPTH_TEST);
  glBindVertexArray(emptyArray);
  glBindFramebuffer(GL_FRAMEBUFFER, occlusionRaw.framebuffer);
  occlusionShader.use();
  occlusionShader.set("depthTexture", 0);
  occlusionShader.set("projection", projection);
  occlusionShader.set("inverseProjection", glm::inverse(projection));
  bindTexture(0, GL_TEXTURE_2D, smallDepth);
  glDrawArrays(GL_TRIANGLES, 0, 3);

  glBindFramebuffer(GL_FRAMEBUFFER, occlusion.framebuffer);
  occlusionBlur.use();
  occlusionBlur.set("source", 0);
  occlusionBlur.set("depthTexture", 1);
  occlusionBlur.set("inverseProjection", glm::inverse(projection));
  bindTexture(0, GL_TEXTURE_2D, occlusionRaw.texture);
  bindTexture(1, GL_TEXTURE_2D, smallDepth);
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glEnable(GL_DEPTH_TEST);
}

void Renderer::setWind(Shader &shader, const Scene &scene) {
  shader.set("windTime", scene.time);
  shader.set("windStrength", scene.environment.wind);
}

void Renderer::setSky(Shader &shader, const Scene &scene, const glm::vec3 &toSun) {
  const Environment &environment = scene.environment;
  shader.set("skyColor", linear(environment.skyColor));
  shader.set("horizonColor", linear(environment.horizonColor));
  shader.set("groundColor", linear(environment.groundColor));
  shader.set("toSun", toSun);
  shader.set("sunLight", linear(environment.sunColor) * environment.sunIntensity);
  shader.set("clouds", environment.clouds);
  shader.set("time", scene.time);
  shader.set("wind", environment.wind);
}

void Renderer::setLight(Shader &shader, const Scene &scene, const Camera &camera) {
  std::vector<const Entity *> lamps;
  for (const Entity &entity : scene.entities()) {
    if (entity.light) {
      lamps.push_back(&entity);
    }
  }
  std::sort(lamps.begin(), lamps.end(), [&](const Entity *a, const Entity *b) {
    return glm::distance(a->transform.position, camera.position) - a->light->range <
           glm::distance(b->transform.position, camera.position) - b->light->range;
  });
  lamps.resize(std::min<size_t>(lamps.size(), MAX_LIGHTS));
  std::vector<glm::vec4> positions;
  std::vector<glm::vec3> colors;
  for (const Entity *lamp : lamps) {
    positions.emplace_back(lamp->transform.position, std::max(lamp->light->range, 0.01f));
    colors.push_back(linear(lamp->light->color) * lamp->light->intensity);
  }
  shader.set("cameraPosition", camera.position);
  shader.set("cameraForward", camera.forward());
  shader.set("ambient", scene.environment.ambient);
  shader.set("fog", scene.environment.fog);
  shader.set("shadowMatrices", shadowMatrices);
  shader.set("cascadeEnds", cascadeEnds);
  shader.set("cascadeTexels", cascadeTexels);
  shader.set("lightCount", static_cast<int>(lamps.size()));
  shader.set("lightPositions", positions);
  shader.set("lightColors", colors);
  shader.set("shadowMap", 3);
  bindTexture(3, GL_TEXTURE_2D_ARRAY, shadowMap);
}

void Renderer::drawWater(const Scene &scene, const Camera &camera, const glm::mat4 &viewProjection) {
  const WaterSettings &water = *scene.environment.water;
  glm::vec3 sun = scene.environment.sunDirection;
  waterShader.use();
  setSky(waterShader, scene, glm::length(sun) > 1e-4f ? -glm::normalize(sun) : glm::vec3(0, 1, 0));
  setLight(waterShader, scene, camera);
  std::vector<glm::vec4> waves;
  for (const Wave &wave : wavesOf(water)) {
    waves.emplace_back(wave.direction, wave.height, wave.speed);
  }
  waterShader.set("waves", waves);
  std::vector<glm::vec4> foam;
  for (size_t i = 0; i < std::min<size_t>(scene.foam.size(), 40); ++i) {
    const Scene::Foam &spot = scene.foam[i];
    foam.emplace_back(spot.place, spot.radius, spot.strength);
  }
  waterShader.set("foamCount", static_cast<int>(foam.size()));
  waterShader.set("foamSpots", foam);
  std::vector<glm::mat4> hullMatrices;
  std::vector<glm::vec4> hullShapes;
  for (size_t i = 0; i < std::min<size_t>(scene.dryHulls.size(), 8); ++i) {
    const Scene::DryHull &hull = scene.dryHulls[i];
    hullMatrices.push_back(hull.toLocal);
    hullShapes.emplace_back(hull.halfWidth, hull.halfLength, hull.pointedFrom, 0.0f);
  }
  waterShader.set("hullCount", static_cast<int>(hullShapes.size()));
  waterShader.set("hullMatrices", hullMatrices);
  waterShader.set("hullShapes", hullShapes);
  waterShader.set("waveTime", scene.time);
  waterShader.set("waterLevel", water.level);
  waterShader.set("waterColor", linear(water.color));
  waterShader.set("clarity", std::max(water.clarity, 0.05f));
  waterShader.set("waveSize", water.waves);
  waterShader.set("reach", 260.0f);
  // Whole steps, or the points would swim along the waves while the camera moves.
  waterShader.set("center", glm::floor(glm::vec2(camera.position.x, camera.position.z)));
  waterShader.set("viewProjection", viewProjection);
  waterShader.set("inverseViewProjection", glm::inverse(viewProjection));
  waterShader.set("screenSize", glm::vec2(width, height));
  waterShader.set("sceneColor", 0);
  waterShader.set("sceneDepth", 1);
  bindTexture(0, GL_TEXTURE_2D, resolved.texture);
  bindTexture(1, GL_TEXTURE_2D, resolvedDepth);
  glDisable(GL_CULL_FACE);
  glBindVertexArray(waterArray);
  glDrawElements(GL_TRIANGLES, waterIndexCount, GL_UNSIGNED_INT, nullptr);
  glEnable(GL_CULL_FACE);
}

void Renderer::drawGrid(const Camera &camera, const glm::mat4 &viewProjection) {
  gridShader.use();
  gridShader.set("inverseViewProjection", glm::inverse(viewProjection));
  gridShader.set("viewProjection", viewProjection);
  gridShader.set("cameraPosition", camera.position);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glDepthMask(GL_FALSE);
  glBindVertexArray(emptyArray);
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);
}

void Renderer::collect(const Scene &scene) {
  items.clear();
  for (const Entity &entity : scene.entities()) {
    if (entity.model.empty()) {
      continue;
    }
    const GpuModel &model = assets.model(entity.model);
    glm::mat4 matrix = entity.transform.matrix();
    glm::vec3 scale = glm::abs(entity.transform.scale);
    items.push_back({&entity, &model, matrix, glm::vec3(matrix * glm::vec4(model.bounds.center(), 1.0f)),
                     glm::length(model.bounds.halfSize() * scale)});
  }
  stats = {static_cast<int>(items.size()), 0};
}

// Near shadows need more detail than far ones, so the view is cut into three parts, each with
// its own shadow map.
void Renderer::drawShadows(const Scene &scene, const Camera &camera, float aspect, const glm::vec3 &toSun) {
  const float distances[CASCADES + 1] = {camera.nearPlane, 14.0f, 42.0f, 130.0f};
  glBindFramebuffer(GL_FRAMEBUFFER, shadowBuffer);
  glDrawBuffer(GL_NONE);
  glReadBuffer(GL_NONE);
  glViewport(0, 0, SHADOW_SIZE, SHADOW_SIZE);
  glEnable(GL_DEPTH_CLAMP); // things between the sun and the map still cast shadows
  depthShader.use();
  setWind(depthShader, scene);

  float height = std::tan(glm::radians(camera.fieldOfView) * 0.5f);
  float corner = glm::length(glm::vec2(height * aspect, height));
  for (int i = 0; i < CASCADES; ++i) {
    float near = distances[i];
    float far = distances[i + 1];
    // A ball around this part of the view keeps its size when the camera turns.
    float middle = std::min((near + far) * 0.5f * (1.0f + corner * corner), far);
    float radius = std::ceil(glm::length(glm::vec2(far - middle, far * corner)));
    glm::vec3 center = camera.position + camera.forward() * middle;

    float texel = 2.0f * radius / SHADOW_SIZE;
    glm::vec3 up = std::abs(toSun.y) > 0.99f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);
    glm::mat4 turn = glm::lookAt(glm::vec3(0.0f), -toSun, up);
    // Moving only by whole shadow pixels stops the edges from shimmering.
    glm::vec3 inLight = glm::vec3(turn * glm::vec4(center, 1.0f));
    inLight.x = std::floor(inLight.x / texel) * texel;
    inLight.y = std::floor(inLight.y / texel) * texel;
    center = glm::vec3(glm::inverse(turn) * glm::vec4(inLight, 1.0f));

    glm::mat4 view = glm::lookAt(center + toSun * radius * 2.0f, center, up);
    glm::mat4 matrix = glm::ortho(-radius, radius, -radius, radius, 0.0f, radius * 4.0f) * view;
    shadowMatrices[i] = matrix;
    cascadeEnds[i] = far;
    cascadeTexels[i] = texel;

    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, shadowMap, 0, i);
    glClear(GL_DEPTH_BUFFER_BIT);
    depthShader.set("viewProjection", matrix);
    for (const Item &item : items) {
      glm::vec3 place = glm::vec3(matrix * glm::vec4(item.center, 1.0f));
      float reach = item.radius / radius;
      if (std::abs(place.x) > 1.0f + reach || std::abs(place.y) > 1.0f + reach) {
        continue;
      }
      depthShader.set("model", item.matrix);
      for (const GpuMesh &mesh : item.model->meshes) {
        mesh.draw();
      }
    }
  }
  glDisable(GL_DEPTH_CLAMP);
}

void Renderer::drawObjects(const Scene &scene, const Camera &camera, const glm::mat4 &viewProjection,
                           const glm::vec3 &toSun) {
  sceneShader.use();
  setSky(sceneShader, scene, toSun);
  setLight(sceneShader, scene, camera);
  setWind(sceneShader, scene);
  sceneShader.set("viewProjection", viewProjection);
  sceneShader.set("screenSize", glm::vec2(width, height));
  sceneShader.set("waterLevel", scene.environment.water ? scene.environment.water->level : -1e6f);
  sceneShader.set("colorTexture", 0);
  sceneShader.set("normalTexture", 1);
  sceneShader.set("surfaceTexture", 2);
  sceneShader.set("occlusion", 4);
  bindTexture(4, GL_TEXTURE_2D, occlusion.texture);

  Frustum frustum(viewProjection);
  for (const Item &item : items) {
    if (!frustum.sees(item.center, item.radius)) {
      continue;
    }
    ++stats.drawn;
    sceneShader.set("model", item.matrix);
    sceneShader.set("normalMatrix", glm::transpose(glm::inverse(glm::mat3(item.matrix))));
    const auto &settings = item.entity->material;
    for (const GpuMesh &mesh : item.model->meshes) {
      const MaterialData &material = item.model->materials[static_cast<size_t>(mesh.material)];
      auto image = [&](int index, GLuint fallback) {
        return index >= 0 ? static_cast<GLuint>(item.model->textures[static_cast<size_t>(index)]) : fallback;
      };
      glm::vec4 color = material.color;
      GLuint colorTexture = image(material.colorImage, assets.white());
      GLuint normalTexture = image(material.normalImage, assets.flatNormal());
      bool hasNormals = material.normalImage >= 0;
      if (settings) {
        color *= glm::vec4(linear(settings->color), 1.0f);
        if (!settings->texture.empty()) {
          colorTexture = assets.texture(settings->texture);
          normalTexture = assets.normalsFor(settings->texture);
          hasNormals = normalTexture != assets.flatNormal();
        }
      }
      sceneShader.set("baseColor", color);
      sceneShader.set("metallic", settings ? settings->metallic : material.metallic);
      sceneShader.set("roughness", settings ? settings->roughness : material.roughness);
      sceneShader.set("emission", settings ? linear(settings->emission) * 4.0f : material.emission);
      sceneShader.set("tiling", settings && !settings->texture.empty() ? settings->tiling : 0.0f);
      sceneShader.set("hasNormalTexture", hasNormals);
      bindTexture(0, GL_TEXTURE_2D, colorTexture);
      bindTexture(1, GL_TEXTURE_2D, normalTexture);
      bindTexture(2, GL_TEXTURE_2D, image(material.surfaceImage, assets.white()));
      mesh.draw();
    }
  }

  // Last, because the depth test then skips all the sky that is hidden.
  glDepthFunc(GL_LEQUAL);
  skyShader.use();
  setSky(skyShader, scene, toSun);
  skyShader.set("cameraPosition", camera.position);
  skyShader.set("inverseViewProjection", glm::inverse(viewProjection));
  glBindVertexArray(emptyArray);
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glDepthFunc(GL_LESS);
}

void Renderer::line(const glm::vec3 &from, const glm::vec3 &to, const glm::vec3 &color) {
  lines.push_back({from, linear(color)});
  lines.push_back({to, linear(color)});
}

void Renderer::box(const glm::mat4 &transform, const Bounds &bounds, const glm::vec3 &color) {
  glm::vec3 corners[8];
  for (int i = 0; i < 8; ++i) {
    glm::vec3 local((i & 1) ? bounds.max.x : bounds.min.x, (i & 2) ? bounds.max.y : bounds.min.y,
                    (i & 4) ? bounds.max.z : bounds.min.z);
    corners[i] = glm::vec3(transform * glm::vec4(local, 1.0f));
  }
  for (int i = 0; i < 8; ++i) {
    for (int bit = 1; bit < 8; bit <<= 1) {
      if (!(i & bit)) {
        line(corners[i], corners[i | bit], color);
      }
    }
  }
}

void Renderer::drawLines(const glm::mat4 &viewProjection) {
  if (lines.empty()) {
    return;
  }
  lineShader.use();
  lineShader.set("viewProjection", viewProjection);
  glBindVertexArray(lineArray);
  glBindBuffer(GL_ARRAY_BUFFER, lineBuffer);
  glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(lines.size() * sizeof(LineVertex)), lines.data(),
               GL_STREAM_DRAW);
  glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(lines.size()));
  lines.clear();
}

void Renderer::drawBloom() {
  auto pass = [](const Target &target, GLuint source) {
    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    glViewport(0, 0, target.width, target.height);
    bindTexture(0, GL_TEXTURE_2D, source);
    glDrawArrays(GL_TRIANGLES, 0, 3);
  };
  bloomDown.use();
  bloomDown.set("source", 0);
  for (size_t i = 0; i < bloomChain.size(); ++i) {
    bloomDown.set("first", i == 0);
    pass(bloomChain[i], i == 0 ? resolved.texture : bloomChain[i - 1].texture);
  }
  bloomUp.use();
  bloomUp.set("source", 0);
  glEnable(GL_BLEND);
  glBlendFunc(GL_ONE, GL_ONE);
  for (size_t i = bloomChain.size() - 1; i > 0; --i) {
    pass(bloomChain[i - 1], bloomChain[i].texture);
  }
  glDisable(GL_BLEND);
}
