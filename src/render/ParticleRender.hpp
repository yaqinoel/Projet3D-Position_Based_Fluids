#pragma once

#include <glad/gl.h>

#include <glm/glm.hpp>
#include <vector>

#include "Particle.hpp"

class ParticleRender {
   public:
    ParticleRender();
    ~ParticleRender();

    ParticleRender(const ParticleRender&) = delete;
    ParticleRender& operator=(const ParticleRender&) = delete;

    void upload(const std::vector<Particle>& particles, const std::vector<float>* debugValues);
    void draw() const;  // draw particles in openGL

    glm::vec2 depthRange(const glm::mat4& view) const;

   private:
    GLuint vao = 0;
    GLuint vbo = 0;
    GLsizei particleCount = 0;
    std::vector<float> vertexData;
};