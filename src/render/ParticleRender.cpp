#include "ParticleRender.hpp"

#include <cstddef>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_access.hpp>
#include <stdexcept>

// constructor for particle render
ParticleRender::ParticleRender() {
    // create VAO and VBO
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        1, 1, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

// delete vao and vbo when descontruct render
ParticleRender::~ParticleRender() {
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
}

// pack particle positions and optional debug values for drawing
void ParticleRender::upload(const std::vector<Particle>& particles,
                            const std::vector<float>* debugValues) {
    if (debugValues && debugValues->size() != particles.size()) {
        throw std::invalid_argument("Each particle needs one debug value");
    }

    const auto count = static_cast<std::ptrdiff_t>(particles.size());
    vertexData.resize(particles.size() * 4);
#ifdef _OPENMP
#pragma omp parallel for schedule(static) if (count >= 512)
#endif
    for (std::ptrdiff_t i = 0; i < count; ++i) {
        const auto& position = particles[i].position;
        const std::size_t base = 4 * i;
        vertexData[base] = position.x;
        vertexData[base + 1] = position.y;
        vertexData[base + 2] = position.z;
        vertexData[base + 3] = debugValues ? (*debugValues)[i] : 0.0f;
    }

    const auto sizeInBytes = static_cast<GLsizeiptr>(vertexData.size() * sizeof(float));

    // upload positions to vbo (gpu)
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeInBytes, vertexData.data(), GL_STREAM_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    particleCount = static_cast<GLsizei>(particles.size());
}

glm::vec2 ParticleRender::depthRange(const glm::mat4& view) const {
    const glm::vec4 row = glm::row(view, 2);
    const float inf = std::numeric_limits<float>::max();
    float dMin = inf;
    float dMax = -inf;
    const auto n = static_cast<std::ptrdiff_t>(particleCount);

#ifdef _OPENMP
#pragma omp parallel for schedule(static) if (n >= 512) reduction(min : dMin) reduction(max : dMax)
#endif
    for (std::ptrdiff_t i = 0; i < n; ++i) {
        const float* p = &vertexData[4 * i];
        if (!std::isfinite(p[0]) || !std::isfinite(p[1]) || !std::isfinite(p[2])) {
            continue;
        }
        const float d = -(row.x * p[0] + row.y * p[1] + row.z * p[2] + row.w);
        dMin = std::min(dMin, d);
        dMax = std::max(dMax, d);
    }

    if (dMin > dMax) {
        return {0.0f, 1.0f};
    }
    return {dMin, dMax};
}

// draw particles as points in openGL
void ParticleRender::draw() const {
    glBindVertexArray(vao);
    glDrawArrays(GL_POINTS, 0, particleCount);
    glBindVertexArray(0);
}