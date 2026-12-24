#include "Point.hpp"
#include <cmath>

Point::Point(float size) : pointSize(size) {
  vertices = {0.0f, 0.0f, 0.0f};
  colors = {1.0f, 1.0f, 1.0f};
  normals = {0.0f, 1.0f, 0.0f};
}

void Point::draw() {
  glPushMatrix();
  applyTransformations();

  float modelview[16];
  glGetFloatv(GL_MODELVIEW_MATRIX, modelview);

  // The translation column is the point's position relative to the camera.
  float distance = std::sqrt(modelview[12] * modelview[12] +
                             modelview[13] * modelview[13] +
                             modelview[14] * modelview[14]);

  float adjustedSize = pointSize / (distance * 0.1f + 1.0f);
  if (adjustedSize < 1.0f) {
    adjustedSize = 1.0f;
  }

  // A point has no surface, so lighting would only darken its colour.
  glDisable(GL_LIGHTING);
  glPointSize(adjustedSize);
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
  glEnable(GL_LIGHTING);
  glPopMatrix();
}

void Point::update(float) {}
