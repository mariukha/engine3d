#include "Cylinder.hpp"

#ifdef __APPLE__
#include <OpenGL/glu.h>
#else
#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/glu.h>
#endif

Cylinder::Cylinder(float radius, float height, int sectors)
    : radius(radius), height(height), sectors(sectors) {
  quadric = gluNewQuadric();
  gluQuadricTexture(quadric, GL_TRUE);
  gluQuadricNormals(quadric, GLU_SMOOTH);
}

Cylinder::~Cylinder() {
  if (quadric) {
    gluDeleteQuadric(quadric);
  }
}

void Cylinder::draw() {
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

  float halfHeight = height * 0.5f;

  glPushMatrix();
  glTranslatef(0.0f, -halfHeight, 0.0f);
  glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
  gluCylinder(quadric, radius, radius, height, sectors, 1);
  glPopMatrix();

  glPushMatrix();
  glTranslatef(0.0f, halfHeight, 0.0f);
  glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
  gluDisk(quadric, 0.0, radius, sectors, 1);
  glPopMatrix();

  glPushMatrix();
  glTranslatef(0.0f, -halfHeight, 0.0f);
  glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
  gluDisk(quadric, 0.0, radius, sectors, 1);
  glPopMatrix();

  if (textureID != 0) {
    glDisable(GL_TEXTURE_2D);
  }

  glPopMatrix();
}

void Cylinder::update(float dt) {}
