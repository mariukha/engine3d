#include "ShapeRenderer.hpp"
#include <GLFW/glfw3.h>

void ShapeRenderer::drawAxes(float length) {
    float vertices[] = {
        0.0f, 0.0f, 0.0f,
        length, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f,
        0.0f, length, 0.0f,
        0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, length
    };

    float colors[] = {
        1.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f,
        0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 1.0f,
        0.0f, 0.0f, 1.0f
    };

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);

    glVertexPointer(3, GL_FLOAT, 0, vertices);
    glColorPointer(3, GL_FLOAT, 0, colors);

    glDrawArrays(GL_LINES, 0, 6);

    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
}