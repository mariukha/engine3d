#include "Point.hpp"

Point::Point(float size) : pointSize(size) {
  vertices = {0.0f, 0.0f, 0.0f};
  colors = {1.0f, 1.0f, 1.0f};
  normals = {0.0f, 1.0f, 0.0f};
}

void Point::draw() {
  glPushMatrix();
  applyTransformations();

  glPointSize(pointSize);

  glEnableClientState(GL_VERTEX_ARRAY);

  if (!colors.empty()) {
    glEnableClientState(GL_COLOR_ARRAY);
    glColorPointer(3, GL_FLOAT, 0, colors.data());
  }

  glVertexPointer(3, GL_FLOAT, 0, vertices.data());

  glDrawArrays(GL_POINTS, 0, 1);

  glDisableClientState(GL_COLOR_ARRAY);
  glDisableClientState(GL_VERTEX_ARRAY);

  glPointSize(1.0f);

  glPopMatrix();
}

void Point::update(float dt) {}
