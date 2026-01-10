#pragma once

#include "GameObject.hpp"
#include <vector>

class MeshObject : public GameObject {
protected:
    std::vector<float> vertices;
    std::vector<float> normals;
    std::vector<float> colors;
    std::vector<unsigned int> indices;

    float shininess = 64.0f;
    float specular[4] = {1.0f, 1.0f, 1.0f, 1.0f};

public:
    virtual void draw() override {
        glPushMatrix();
        applyTransformations();

        glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT, GL_SHININESS, shininess);

        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_NORMAL_ARRAY);

        glVertexPointer(3, GL_FLOAT, 0, vertices.data());
        glNormalPointer(GL_FLOAT, 0, normals.data());

        if (!colors.empty()) {
            glEnableClientState(GL_COLOR_ARRAY);
            glColorPointer(3, GL_FLOAT, 0, colors.data());
        }

        if (!indices.empty()) {
            glDrawElements(GL_TRIANGLES, static_cast<int>(indices.size()), GL_UNSIGNED_INT, indices.data());
        }

        if (!colors.empty()) {
            glDisableClientState(GL_COLOR_ARRAY);
        }

        glDisableClientState(GL_NORMAL_ARRAY);
        glDisableClientState(GL_VERTEX_ARRAY);

        glPopMatrix();
    }
};
