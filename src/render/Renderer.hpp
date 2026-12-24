#pragma once

#include "core/Scene.hpp"
#include "render/Assets.hpp"
#include "render/Camera.hpp"
#include "render/Shader.hpp"

// Draws a scene in four passes: shadows, objects with light, glow, and the final picture.
class Renderer {
public:
  struct Statistics {
    int objects = 0;
    int drawn = 0;
  };

  explicit Renderer(Assets &assets);

  bool showGrid = false; // one line for each metre, for the editor

  // Draws into a part of the window. The corner is counted in pixels from the bottom left.
  void draw(const Scene &scene, const Camera &camera, const glm::ivec2 &corner, const glm::ivec2 &size);

  // Lines for the next draw() call only.
  void line(const glm::vec3 &from, const glm::vec3 &to, const glm::vec3 &color);
  void box(const glm::mat4 &transform, const Bounds &bounds, const glm::vec3 &color);

  const Statistics &statistics() const { return stats; }

private:
  static constexpr int CASCADES = 3;
  static constexpr int SHADOW_SIZE = 2048;
  static constexpr int BLOOM_LEVELS = 5;
  static constexpr int MAX_LIGHTS = 16;

  struct Item {
    const Entity *entity;
    const GpuModel *model;
    glm::mat4 matrix;
    glm::vec3 center;
    float radius;
  };
  struct Target {
    GlFramebuffer framebuffer;
    GlTexture texture;
    int width = 0;
    int height = 0;
  };
  struct LineVertex {
    glm::vec3 position;
    glm::vec3 color;
  };

  void resize(int width, int height);
  void collect(const Scene &scene);
  void findOcclusion(const Camera &camera, const glm::mat4 &viewProjection);
  void drawWater(const Scene &scene, const Camera &camera, const glm::mat4 &viewProjection);
  void drawGrid(const Camera &camera, const glm::mat4 &viewProjection);
  void resolve(GLbitfield what);
  void setSky(Shader &shader, const Scene &scene, const glm::vec3 &toSun);
  void setLight(Shader &shader, const Scene &scene, const Camera &camera);
  void setWind(Shader &shader, const Scene &scene);
  void drawShadows(const Scene &scene, const Camera &camera, float aspect, const glm::vec3 &toSun);
  void drawObjects(const Scene &scene, const Camera &camera, const glm::mat4 &viewProjection,
                   const glm::vec3 &toSun);
  void drawLines(const glm::mat4 &viewProjection);
  void drawBloom();
  void buildWater();
  static Target createTarget(int width, int height, GLenum format = GL_RGBA16F);

  Assets &assets;
  Shader sceneShader, depthShader, skyShader, lineShader, bloomDown, bloomUp, output;
  Shader occlusionShader, occlusionBlur, waterShader, gridShader;
  GlVertexArray emptyArray;

  int width = 0;
  int height = 0;
  GlFramebuffer sceneBuffer; // several samples per pixel for smooth edges
  GlRenderbuffer sceneColor, sceneDepth;
  Target resolved;
  GlTexture resolvedDepth;
  std::vector<Target> bloomChain;
  Target occlusionRaw, occlusion; // at half the size, which is enough for soft shadows
  GlFramebuffer smallDepthBuffer;
  GlTexture smallDepth;

  GlFramebuffer shadowBuffer;
  GlTexture shadowMap;
  std::vector<glm::mat4> shadowMatrices;
  std::vector<float> cascadeEnds, cascadeTexels;

  GlVertexArray waterArray;
  GlBuffer waterVertices, waterIndices;
  GLsizei waterIndexCount = 0;

  GlVertexArray lineArray;
  GlBuffer lineBuffer;
  std::vector<LineVertex> lines;

  std::vector<Item> items;
  Statistics stats;
};
