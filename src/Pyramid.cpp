#include "Pyramid.hpp"

<<<<<<< HEAD
Pyramid::Pyramid(float size) {
    vertices = {
        0.0f * size,  1.0f * size,  0.0f * size,
       -1.0f * size, -1.0f * size,  1.0f * size,
        1.0f * size, -1.0f * size,  1.0f * size,

        0.0f * size,  1.0f * size,  0.0f * size,
        1.0f * size, -1.0f * size,  1.0f * size,
        1.0f * size, -1.0f * size, -1.0f * size,

        0.0f * size,  1.0f * size,  0.0f * size,
        1.0f * size, -1.0f * size, -1.0f * size,
       -1.0f * size, -1.0f * size, -1.0f * size,

        0.0f * size,  1.0f * size,  0.0f * size,
       -1.0f * size, -1.0f * size, -1.0f * size,
       -1.0f * size, -1.0f * size,  1.0f * size,

       -1.0f * size, -1.0f * size,  1.0f * size,
        1.0f * size, -1.0f * size,  1.0f * size,
        1.0f * size, -1.0f * size, -1.0f * size,

       -1.0f * size, -1.0f * size,  1.0f * size,
        1.0f * size, -1.0f * size, -1.0f * size,
       -1.0f * size, -1.0f * size, -1.0f * size
    };

    normals = {
=======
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
>>>>>>> c329567566609eff9753a8d4c5a73525e7521138
        0.0f, 0.5f, 0.8f,
        0.0f, 0.5f, 0.8f,
        0.0f, 0.5f, 0.8f,

        0.8f, 0.5f, 0.0f,
        0.8f, 0.5f, 0.0f,
        0.8f, 0.5f, 0.0f,

        0.0f, 0.5f, -0.8f,
        0.0f, 0.5f, -0.8f,
        0.0f, 0.5f, -0.8f,

<<<<<<< HEAD
       -0.8f, 0.5f, 0.0f,
       -0.8f, 0.5f, 0.0f,
       -0.8f, 0.5f, 0.0f,
=======
        -0.8f, 0.5f, 0.0f,
        -0.8f, 0.5f, 0.0f,
        -0.8f, 0.5f, 0.0f,
>>>>>>> c329567566609eff9753a8d4c5a73525e7521138

        0.0f, -1.0f, 0.0f,
        0.0f, -1.0f, 0.0f,
        0.0f, -1.0f, 0.0f,

        0.0f, -1.0f, 0.0f,
        0.0f, -1.0f, 0.0f,
        0.0f, -1.0f, 0.0f
    };

<<<<<<< HEAD
    colors = {
        0.0f, 0.8f, 0.0f,
        0.0f, 0.8f, 0.0f,
        0.0f, 0.8f, 0.0f,

        0.0f, 0.9f, 0.0f,
        0.0f, 0.9f, 0.0f,
        0.0f, 0.9f, 0.0f,

        0.0f, 0.7f, 0.0f,
        0.0f, 0.7f, 0.0f,
        0.0f, 0.7f, 0.0f,

        0.0f, 0.6f, 0.0f,
        0.0f, 0.6f, 0.0f,
        0.0f, 0.6f, 0.0f,

        0.0f, 0.5f, 0.0f,
        0.0f, 0.5f, 0.0f,
        0.0f, 0.5f, 0.0f,

        0.0f, 0.5f, 0.0f,
        0.0f, 0.5f, 0.0f,
        0.0f, 0.5f, 0.0f
    };

    for (unsigned int i = 0; i < 18; ++i) {
        indices.push_back(i);
    }
}

void Pyramid::update(float dt) {
=======
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);

    glVertexPointer(3, GL_FLOAT, 0, vertices);
    glNormalPointer(GL_FLOAT, 0, normals);

    glColor3f(0.0f, 0.8f, 0.0f);
    glDrawArrays(GL_TRIANGLES, 0, 18);

    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glPopMatrix();
>>>>>>> c329567566609eff9753a8d4c5a73525e7521138
}
