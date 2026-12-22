#include "ColliderRender.hpp"

#include <cmath>
#include <glm/gtc/constants.hpp>

#include "Colliders.hpp"

// set up the vertex array and buffer for collider lines
ColliderRender::ColliderRender() {
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

// release the collider line buffer and vertex array
ColliderRender::~ColliderRender() {
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
}

// draw wireframes using the active collider shapes and poses
void ColliderRender::draw(const ColliderSet& colliders) {
    for (const auto& box : colliders.boxContainers) {
        boxRender.upload(box);
        boxRender.draw();
    }

    lineVertices.clear();
    const auto line = [&](const Transform& pose, glm::vec3 a, glm::vec3 b) {
        a = pose.toWorldPoint(a);
        b = pose.toWorldPoint(b);
        lineVertices.insert(lineVertices.end(), {a.x, a.y, a.z, b.x, b.y, b.z});
    };

    for (const auto& plane : colliders.planes) {
        const float x = plane.halfSize.x;
        const float z = plane.halfSize.y;
        line(plane.transform, {-x, 0, -z}, {x, 0, -z});
        line(plane.transform, {x, 0, -z}, {x, 0, z});
        line(plane.transform, {x, 0, z}, {-x, 0, z});
        line(plane.transform, {-x, 0, z}, {-x, 0, -z});
    }
    for (const auto& sphere : colliders.sphereContainers) {
        // draw one great circle in each of the three coordinate planes
        constexpr int segments = 48;
        for (int axis = 0; axis < 3; ++axis) {
            const auto point = [&](int i) {
                const float angle = glm::two_pi<float>() * static_cast<float>(i) / segments;
                glm::vec3 p(0.0f);
                p[(axis + 1) % 3] = sphere.radius * std::cos(angle);
                p[(axis + 2) % 3] = sphere.radius * std::sin(angle);
                return p;
            };
            for (int i = 0; i < segments; ++i) line(sphere.transform, point(i), point(i + 1));
        }
    }
    for (const auto& collider : colliders.meshColliders) {
        const auto& mesh = collider.getVolume().getMesh();
        for (const auto& face : mesh.triangles) {
            line(collider.transform, mesh.vertices[face.x], mesh.vertices[face.y]);
            line(collider.transform, mesh.vertices[face.y], mesh.vertices[face.z]);
            line(collider.transform, mesh.vertices[face.z], mesh.vertices[face.x]);
        }
    }

    if (lineVertices.empty()) return;
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(lineVertices.size() * sizeof(float)),
                 lineVertices.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(lineVertices.size() / 3));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}
