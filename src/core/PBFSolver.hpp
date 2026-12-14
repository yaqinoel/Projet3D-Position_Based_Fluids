#pragma once

#include <memory>
#include <random>
#include <vector>
#include "Particle.hpp"
#include "Colliders.hpp"
#include "NeighborSearchEngine.hpp"
#include "SimulationDebug.hpp"
#include "SimulationParams.hpp"

class PBFSolver {
public:
    explicit PBFSolver(float density, const std::vector<Particle>& initialParticles, const SimulationParams& params);
    PBFSolver(float density, const std::vector<Particle>& initialParticles, const SimulationParams&& params) = delete;

    void step(float dt, const ColliderSet& colliders);

    [[nodiscard]]
    const std::vector<Particle>& getParticles() const;
    void setParticles(const std::vector<Particle>& particles);
    void invalidateDebugValues();
    [[nodiscard]] bool readDebugValues(DebugMode mode, std::vector<float>& values) const;

private:
    void prepareCollisionRngs(std::size_t threadCount);
    std::mt19937& collisionRngForThread();

    float restDensity;
    std::size_t numParticles;
    std::vector<Particle> particles;    // particles during the simulation
    std::vector<float> masses;
    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> velocity;
    std::vector<glm::vec3> predictPositions; // positions predicted for all particles
    std::vector<glm::vec3> deltaPositions;
    std::vector<glm::vec3> vorticity;
    std::vector<glm::vec3> xsphVelocityCorrection;
    std::vector<float> lamda;
    std::vector<float> density;
    std::vector<float> constraintDensity;
    const SimulationParams& params; // owned by the caller and must outlive the solver
    std::unique_ptr<NeighborSearchEngine> searchEngine;
    static constexpr std::mt19937::result_type collisionSeed = 42;
    std::vector<std::mt19937> collisionRngs;
    bool hasStepData = false;
};
