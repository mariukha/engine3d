#include "Pyramid.hpp"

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

    texCoords = {
        0.5f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,

        0.5f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,

        0.5f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,

        0.5f, 1.0f,
        0.0f, 0.0f,
        1.0f, 0.0f,

        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,

        1.0f, 0.0f,
        0.0f, 1.0f,
        0.0f, 0.0f
    };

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
}
