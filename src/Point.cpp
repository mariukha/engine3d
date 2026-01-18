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

    float camX = -(modelview[0] * modelview[12] + modelview[1] * modelview[13] + modelview[2] * modelview[14]);
    float camY = -(modelview[4] * modelview[12] + modelview[5] * modelview[13] + modelview[6] * modelview[14]);
    float camZ = -(modelview[8] * modelview[12] + modelview[9] * modelview[13] + modelview[10] * modelview[14]);

    float dx = position.x - camX;
    float dy = position.y - camY;
    float dz = position.z - camZ;
    float distance = std::sqrt(dx * dx + dy * dy + dz * dz);

    float adjustedSize = pointSize / (distance * 0.1f + 1.0f);
    if (adjustedSize < 1.0f) {
        adjustedSize = 1.0f;
    }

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

    glPopMatrix();
}

void Point::update(float dt) {
}
