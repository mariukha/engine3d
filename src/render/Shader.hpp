#pragma once

#include "render/GlObject.hpp"

#include <glm/glm.hpp>

#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

class Shader {
public:
  Shader() = default;
  // Files may use #include "name" for others in the same folder. Throws std::runtime_error.
  Shader(const std::filesystem::path &vertexFile, const std::filesystem::path &fragmentFile);

  void use() const { glUseProgram(program); }

  // The shader has to be in use.
  void set(const char *name, int value);
  void set(const char *name, bool value) { set(name, static_cast<int>(value)); }
  void set(const char *name, float value);
  void set(const char *name, const glm::vec2 &value);
  void set(const char *name, const glm::vec3 &value);
  void set(const char *name, const glm::vec4 &value);
  void set(const char *name, const glm::mat3 &value);
  void set(const char *name, const glm::mat4 &value);
  void set(const char *name, const std::vector<float> &values);
  void set(const char *name, const std::vector<glm::vec3> &values);
  void set(const char *name, const std::vector<glm::vec4> &values);
  void set(const char *name, const std::vector<glm::mat4> &values);

private:
  GLint location(const char *name);

  GlProgram program;
  std::unordered_map<std::string, GLint> locations;
};
