#pragma once

#include <vector>
#include "Particle.hpp"
#include "BoxContainer.hpp"
#include "NeighborSearchEngine.hpp"
#include "SimulationDebug.hpp"
#include "SimulationParams.hpp"

class PBFSolver {
public:
    explicit PBFSolver(const float density, const std::vector<Particle>& initialParticles, BoxContainer box, SimulationParams params);

    void step(float dt);

    [[nodiscard]]
    const std::vector<Particle>& getParticles() const;
    void setParticles(const std::vector<Particle>& particles);
    void setContainer(const BoxContainer& updatedContainer);
    const BoxContainer& getContainer() const;
    [[nodiscard]] bool readDebugValues(DebugMode mode, std::vector<float>& values) const;

private:
    const float restDensity;
    std::size_t numParticles;
    std::vector<Particle> particles;    // particles during the simulation
    std::vector<glm::vec3> predictPositions; // positions predicted for all particles
    std::vector<glm::vec3> deltaPositions;
    std::vector<glm::vec3> vorticity;
    std::vector<glm::vec3> xsphVelocityCorrection;
    std::vector<float> lamda;
    std::vector<float> density;
    std::vector<float> constraintDensity;
    BoxContainer container; // container for particles
    bool containerShrank = false;
    SimulationParams params; // parameters for simulation
    NeighborSearchEngineHashGrid searchEngine;
    bool hasStepData = false;
};
