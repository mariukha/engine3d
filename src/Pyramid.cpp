#include "Pyramid.hpp"

Pyramid::Pyramid(float size) : size(size) {}

void Pyramid::draw() {
    glPushMatrix();
    applyTransformations();
    glScalef(size, size, size);

    static const float vertices[] = {
        // Front face
        0.0f, 1.0f, 0.0f,
        -1.0f, -1.0f, 1.0f,
        1.0f, -1.0f, 1.0f,

        // Right face
        0.0f, 1.0f, 0.0f,
        1.0f, -1.0f, 1.0f,
        1.0f, -1.0f, -1.0f,

        // Back face
        0.0f, 1.0f, 0.0f,
        1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,

        // Left face
        0.0f, 1.0f, 0.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, 1.0f,

        // Base (2 triangles)
        -1.0f, -1.0f, 1.0f,
        1.0f, -1.0f, 1.0f,
        1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f, 1.0f,
        1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f
    };

    static const float normals[] = {
        0.0f, 0.5f, 0.8f,
        0.0f, 0.5f, 0.8f,
        0.0f, 0.5f, 0.8f,

        0.8f, 0.5f, 0.0f,
        0.8f, 0.5f, 0.0f,
        0.8f, 0.5f, 0.0f,

        0.0f, 0.5f, -0.8f,
        0.0f, 0.5f, -0.8f,
        0.0f, 0.5f, -0.8f,

        -0.8f, 0.5f, 0.0f,
        -0.8f, 0.5f, 0.0f,
        -0.8f, 0.5f, 0.0f,

        0.0f, -1.0f, 0.0f,
        0.0f, -1.0f, 0.0f,
        0.0f, -1.0f, 0.0f,

        0.0f, -1.0f, 0.0f,
        0.0f, -1.0f, 0.0f,
        0.0f, -1.0f, 0.0f
    };

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);

    glVertexPointer(3, GL_FLOAT, 0, vertices);
    glNormalPointer(GL_FLOAT, 0, normals);

    glColor3f(0.0f, 0.8f, 0.0f);
    glDrawArrays(GL_TRIANGLES, 0, 18);

    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glPopMatrix();
}
