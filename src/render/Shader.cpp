#include "render/Shader.hpp"

#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace {

std::string readSource(const fs::path &path) {
  std::ifstream file(path);
  if (!file) {
    throw std::runtime_error("Cannot open shader " + path.string());
  }
  std::ostringstream source;
  std::string line;
  while (std::getline(file, line)) {
    if (line.rfind("#include", 0) == 0) {
      size_t begin = line.find('"') + 1;
      source << readSource(path.parent_path() / line.substr(begin, line.rfind('"') - begin));
    } else {
      source << line << '\n';
    }
  }
  return source.str();
}

GLuint compile(GLenum type, const fs::path &path) {
  std::string source = "#version 330 core\n" + readSource(path);
  const char *text = source.c_str();
  GLuint shader = glCreateShader(type);
  glShaderSource(shader, 1, &text, nullptr);
  glCompileShader(shader);
  GLint ok = 0;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char message[2048];
    glGetShaderInfoLog(shader, sizeof message, nullptr, message);
    glDeleteShader(shader);
    throw std::runtime_error(path.filename().string() + ": " + message);
  }
  return shader;
}

} // namespace

Shader::Shader(const fs::path &vertexFile, const fs::path &fragmentFile) : program(glCreateProgram()) {
  GLuint vertex = compile(GL_VERTEX_SHADER, vertexFile);
  GLuint fragment = compile(GL_FRAGMENT_SHADER, fragmentFile);
  glAttachShader(program, vertex);
  glAttachShader(program, fragment);
  glLinkProgram(program);
  glDeleteShader(vertex);
  glDeleteShader(fragment);
  GLint ok = 0;
  glGetProgramiv(program, GL_LINK_STATUS, &ok);
  if (!ok) {
    char message[2048];
    glGetProgramInfoLog(program, sizeof message, nullptr, message);
    throw std::runtime_error(fragmentFile.filename().string() + ": " + message);
  }
}

GLint Shader::location(const char *name) {
  auto found = locations.find(name);
  if (found == locations.end()) {
    found = locations.emplace(name, glGetUniformLocation(program, name)).first;
  }
  return found->second;
}

void Shader::set(const char *name, int value) {
  glUniform1i(location(name), value);
}
void Shader::set(const char *name, float value) {
  glUniform1f(location(name), value);
}
void Shader::set(const char *name, const glm::vec2 &value) {
  glUniform2fv(location(name), 1, glm::value_ptr(value));
}
void Shader::set(const char *name, const glm::vec3 &value) {
  glUniform3fv(location(name), 1, glm::value_ptr(value));
}
void Shader::set(const char *name, const glm::vec4 &value) {
  glUniform4fv(location(name), 1, glm::value_ptr(value));
}
void Shader::set(const char *name, const glm::mat3 &value) {
  glUniformMatrix3fv(location(name), 1, GL_FALSE, glm::value_ptr(value));
}
void Shader::set(const char *name, const glm::mat4 &value) {
  glUniformMatrix4fv(location(name), 1, GL_FALSE, glm::value_ptr(value));
}
void Shader::set(const char *name, const std::vector<float> &values) {
  if (!values.empty()) {
    glUniform1fv(location(name), static_cast<GLsizei>(values.size()), values.data());
  }
}
void Shader::set(const char *name, const std::vector<glm::vec3> &values) {
  if (!values.empty()) {
    glUniform3fv(location(name), static_cast<GLsizei>(values.size()), glm::value_ptr(values[0]));
  }
}
void Shader::set(const char *name, const std::vector<glm::vec4> &values) {
  if (!values.empty()) {
    glUniform4fv(location(name), static_cast<GLsizei>(values.size()), glm::value_ptr(values[0]));
  }
}
void Shader::set(const char *name, const std::vector<glm::mat4> &values) {
  if (!values.empty()) {
    glUniformMatrix4fv(location(name), static_cast<GLsizei>(values.size()), GL_FALSE,
                       glm::value_ptr(values[0]));
  }
}
