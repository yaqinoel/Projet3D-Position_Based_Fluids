#pragma once

#include "BoxContainerRender.hpp"

#include <vector>

struct ColliderSet;

class ColliderRender {
public:
    ColliderRender();
    ~ColliderRender();

    ColliderRender(const ColliderRender&) = delete;
    ColliderRender& operator=(const ColliderRender&) = delete;

    void draw(const ColliderSet& colliders);

private:
    BoxContainerRender boxRender;
    GLuint vao = 0;
    GLuint vbo = 0;
    std::vector<float> lineVertices;
};
