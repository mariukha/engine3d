#include "Cylinder.hpp"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Cylinder::Cylinder(float radius, float height, int sectors)
    : radius(radius), height(height) {
    generateGeometry(sectors);
}

void Cylinder::generateGeometry(int sectors) {
  float halfHeight = height * 0.5f;
  float sectorStep = 2.0f * static_cast<float>(M_PI) / static_cast<float>(sectors);

  for (int i = 0; i <= sectors; ++i) {
    float angle = static_cast<float>(i) * sectorStep;
    float x = radius * cos(angle);
    float z = radius * sin(angle);
    float u = static_cast<float>(i) / static_cast<float>(sectors);

    vertices.push_back(x);
    vertices.push_back(-halfHeight);
    vertices.push_back(z);

    vertices.push_back(x);
    vertices.push_back(halfHeight);
    vertices.push_back(z);

    float nx = cos(angle);
    float nz = sin(angle);

    normals.push_back(nx);
    normals.push_back(0.0f);
    normals.push_back(nz);

    normals.push_back(nx);
    normals.push_back(0.0f);
    normals.push_back(nz);

    texCoords.push_back(u);
    texCoords.push_back(0.0f);

    texCoords.push_back(u);
    texCoords.push_back(1.0f);

    colors.push_back(0.8f);
    colors.push_back(0.6f);
    colors.push_back(0.2f);

    colors.push_back(0.8f);
    colors.push_back(0.6f);
    colors.push_back(0.2f);
  }

  for (int i = 0; i < sectors; ++i) {
    int bottomLeft = i * 2;
    int bottomRight = (i + 1) * 2;
    int topLeft = bottomLeft + 1;
    int topRight = bottomRight + 1;

    indices.push_back(bottomLeft);
    indices.push_back(bottomRight);
    indices.push_back(topRight);

    indices.push_back(bottomLeft);
    indices.push_back(topRight);
    indices.push_back(topLeft);
  }

  int baseCenterTop = static_cast<int>(vertices.size() / 3);
  vertices.push_back(0.0f);
  vertices.push_back(halfHeight);
  vertices.push_back(0.0f);
  normals.push_back(0.0f);
  normals.push_back(1.0f);
  normals.push_back(0.0f);
  texCoords.push_back(0.5f);
  texCoords.push_back(0.5f);
  colors.push_back(0.8f);
  colors.push_back(0.6f);
  colors.push_back(0.2f);

  int baseCenterBottom = static_cast<int>(vertices.size() / 3);
  vertices.push_back(0.0f);
  vertices.push_back(-halfHeight);
  vertices.push_back(0.0f);
  normals.push_back(0.0f);
  normals.push_back(-1.0f);
  normals.push_back(0.0f);
  texCoords.push_back(0.5f);
  texCoords.push_back(0.5f);
  colors.push_back(0.8f);
  colors.push_back(0.6f);
  colors.push_back(0.2f);

  int capStartIndex = static_cast<int>(vertices.size() / 3);

  for (int i = 0; i <= sectors; ++i) {
    float angle = static_cast<float>(i) * sectorStep;
    float x = radius * cos(angle);
    float z = radius * sin(angle);

    vertices.push_back(x);
    vertices.push_back(halfHeight);
    vertices.push_back(z);
    normals.push_back(0.0f);
    normals.push_back(1.0f);
    normals.push_back(0.0f);
    texCoords.push_back(0.5f + 0.5f * cos(angle));
    texCoords.push_back(0.5f + 0.5f * sin(angle));
    colors.push_back(0.8f);
    colors.push_back(0.6f);
    colors.push_back(0.2f);

    vertices.push_back(x);
    vertices.push_back(-halfHeight);
    vertices.push_back(z);
    normals.push_back(0.0f);
    normals.push_back(-1.0f);
    normals.push_back(0.0f);
    texCoords.push_back(0.5f + 0.5f * cos(angle));
    texCoords.push_back(0.5f + 0.5f * sin(angle));
    colors.push_back(0.8f);
    colors.push_back(0.6f);
    colors.push_back(0.2f);
  }

  for (int i = 0; i < sectors; ++i) {
    int topCurrent = capStartIndex + i * 2;
    int topNext = capStartIndex + (i + 1) * 2;

    indices.push_back(baseCenterTop);
    indices.push_back(topCurrent);
    indices.push_back(topNext);

    int bottomCurrent = capStartIndex + i * 2 + 1;
    int bottomNext = capStartIndex + (i + 1) * 2 + 1;

    indices.push_back(baseCenterBottom);
    indices.push_back(bottomNext);
    indices.push_back(bottomCurrent);
  }
}

void Cylinder::update(float dt) {}
