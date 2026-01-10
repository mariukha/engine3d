#include "Sphere.hpp"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Sphere::Sphere(float radius, int sectors, int stacks) : radius(radius) {
<<<<<<< HEAD
    shininess = 100.0f;
=======
>>>>>>> c329567566609eff9753a8d4c5a73525e7521138
    generateGeometry(sectors, stacks);
}

void Sphere::generateGeometry(int sectors, int stacks) {
    float x, y, z, xy;
<<<<<<< HEAD
    float nx, ny, nz;
    float lengthInv = 1.0f / radius;
=======
    float nx, ny, nz, lengthInv = 1.0f / radius;
>>>>>>> c329567566609eff9753a8d4c5a73525e7521138
    float sectorStep = 2 * M_PI / sectors;
    float stackStep = M_PI / stacks;
    float sectorAngle, stackAngle;

    for (int i = 0; i <= stacks; ++i) {
        stackAngle = M_PI / 2 - i * stackStep;
        xy = radius * cosf(stackAngle);
        z = radius * sinf(stackAngle);

        for (int j = 0; j <= sectors; ++j) {
            sectorAngle = j * sectorStep;

            x = xy * cosf(sectorAngle);
            y = xy * sinf(sectorAngle);

            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(z);

            nx = x * lengthInv;
            ny = y * lengthInv;
            nz = z * lengthInv;

            normals.push_back(nx);
            normals.push_back(ny);
            normals.push_back(nz);
<<<<<<< HEAD

            colors.push_back(0.3f);
            colors.push_back(0.5f);
            colors.push_back(1.0f);
=======
>>>>>>> c329567566609eff9753a8d4c5a73525e7521138
        }
    }

    int k1, k2;
<<<<<<< HEAD

=======
>>>>>>> c329567566609eff9753a8d4c5a73525e7521138
    for (int i = 0; i < stacks; ++i) {
        k1 = i * (sectors + 1);
        k2 = k1 + sectors + 1;

        for (int j = 0; j < sectors; ++j, ++k1, ++k2) {
            if (i != 0) {
                indices.push_back(k1);
                indices.push_back(k2);
                indices.push_back(k1 + 1);
            }

            if (i != (stacks - 1)) {
                indices.push_back(k1 + 1);
                indices.push_back(k2);
                indices.push_back(k2 + 1);
            }
        }
    }
}

<<<<<<< HEAD
void Sphere::update(float dt) {
=======
void Sphere::draw() {
    glPushMatrix();
    applyTransformations();

    glMateriali(GL_FRONT, GL_SHININESS, 100);
    glColor3f(0.3f, 0.5f, 1.0f);

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);

    glVertexPointer(3, GL_FLOAT, 0, vertices.data());
    glNormalPointer(GL_FLOAT, 0, normals.data());

    glDrawElements(GL_TRIANGLES, (unsigned int)indices.size(), GL_UNSIGNED_INT, indices.data());

    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);

    glPopMatrix();
>>>>>>> c329567566609eff9753a8d4c5a73525e7521138
}
