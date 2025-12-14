#pragma once

class Cube {
public:
    Cube(float size = 1.0f);
    ~Cube() = default;

    void draw() const;

private:
    float size;
};
