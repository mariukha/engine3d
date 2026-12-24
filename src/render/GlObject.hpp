#pragma once

#include <glad/gl.h>

#include <utility>

// Owns one OpenGL name and deletes it at the end. Can be moved but not copied.
template <void (*Delete)(GLuint)> class GlObject {
public:
  GlObject() = default;
  explicit GlObject(GLuint id) : id(id) {}
  GlObject(GlObject &&other) noexcept : id(std::exchange(other.id, 0)) {}
  GlObject &operator=(GlObject &&other) noexcept {
    std::swap(id, other.id);
    return *this;
  }
  ~GlObject() {
    if (id) {
      Delete(id);
    }
  }
  operator GLuint() const { return id; }

private:
  GLuint id = 0;
};

inline void deleteBuffer(GLuint id) {
  glDeleteBuffers(1, &id);
}
inline void deleteVertexArray(GLuint id) {
  glDeleteVertexArrays(1, &id);
}
inline void deleteTexture(GLuint id) {
  glDeleteTextures(1, &id);
}
inline void deleteFramebuffer(GLuint id) {
  glDeleteFramebuffers(1, &id);
}
inline void deleteRenderbuffer(GLuint id) {
  glDeleteRenderbuffers(1, &id);
}
inline void deleteProgram(GLuint id) {
  glDeleteProgram(id);
}

using GlBuffer = GlObject<deleteBuffer>;
using GlVertexArray = GlObject<deleteVertexArray>;
using GlTexture = GlObject<deleteTexture>;
using GlFramebuffer = GlObject<deleteFramebuffer>;
using GlRenderbuffer = GlObject<deleteRenderbuffer>;
using GlProgram = GlObject<deleteProgram>;

template <typename Object, typename Generate> Object generate(Generate create) {
  GLuint id = 0;
  create(1, &id);
  return Object(id);
}
