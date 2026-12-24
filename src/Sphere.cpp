#include "Sphere.hpp"

#ifdef __APPLE__
#include <OpenGL/glu.h>
#else
#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/glu.h>
#endif

Sphere::Sphere(float radius, int sectors, int stacks)
    : radius(radius), sectors(sectors), stacks(stacks) {
  shininess = 100.0f;
  quadric = gluNewQuadric();
  gluQuadricTexture(quadric, GL_TRUE);
  gluQuadricNormals(quadric, GLU_SMOOTH);
}

Sphere::~Sphere() {
  if (quadric) {
    gluDeleteQuadric(quadric);
  }
}

void Sphere::draw() {
  glPushMatrix();
  applyTransformations();
  glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
  glMaterialf(GL_FRONT, GL_SHININESS, shininess);

  if (textureID != 0) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glColor3f(1.0f, 1.0f, 1.0f);
  } else if (!colors.empty()) {
    glColor3f(colors[0], colors[1], colors[2]);
  }

  // GLU puts the poles on the Z axis; turn them upright.
  glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
  gluSphere(quadric, radius, sectors, stacks);

  if (textureID != 0) {
    glDisable(GL_TEXTURE_2D);
  }

  glPopMatrix();
}

void Sphere::update(float) {}
