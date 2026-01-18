#pragma once

#include "GameObject.hpp"
#include <vector>

class MeshObject : public GameObject {
protected:
  std::vector<float> vertices;
  std::vector<float> normals;
  std::vector<float> colors;
  std::vector<float> texCoords;
  std::vector<unsigned int> indices;

  GLuint textureID = 0;
  float shininess = 64.0f;
  float specular[4] = {1.0f, 1.0f, 1.0f, 1.0f};

public:
  void setTexture(GLuint id) { textureID = id; }

  void setColor(float r, float g, float b) {
    colors.clear();

    if (vertices.empty()) {
      colors.push_back(r);
      colors.push_back(g);
      colors.push_back(b);
    } else {
      size_t vertexCount = vertices.size() / 3;
      colors.reserve(vertexCount * 3);

      for (size_t i = 0; i < vertexCount; ++i) {
        colors.push_back(r);
        colors.push_back(g);
        colors.push_back(b);
      }
    }
  }

  void setTextureEnabled(bool enabled) {
    if (!enabled) {
      textureID = 0;
    }
  }

  virtual void draw() override {
    glPushMatrix();
    applyTransformations();

    if (textureID != 0) {
      glEnable(GL_TEXTURE_2D);
      glBindTexture(GL_TEXTURE_2D, textureID);
      glEnableClientState(GL_TEXTURE_COORD_ARRAY);
      glTexCoordPointer(2, GL_FLOAT, 0, texCoords.data());
      glColor3f(1.0f, 1.0f, 1.0f);
    } else if (!colors.empty()) {
      glEnableClientState(GL_COLOR_ARRAY);
      glColorPointer(3, GL_FLOAT, 0, colors.data());
    }

    glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT, GL_SHININESS, shininess);

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);

    glVertexPointer(3, GL_FLOAT, 0, vertices.data());
    glNormalPointer(GL_FLOAT, 0, normals.data());

    if (!indices.empty()) {
      glDrawElements(GL_TRIANGLES, static_cast<int>(indices.size()),
                     GL_UNSIGNED_INT, indices.data());
    }

    if (textureID != 0) {
      glDisableClientState(GL_TEXTURE_COORD_ARRAY);
      glDisable(GL_TEXTURE_2D);
    }

    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);

    glPopMatrix();
  }
};
