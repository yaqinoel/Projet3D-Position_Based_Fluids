#include <cmath>
#include <iostream>
#include <stdexcept>

#include "PBFSolver.hpp"
#include "kernelFunctions.hpp"

#include <glm/common.hpp>
#include <glm/geometric.hpp>


namespace {

// create the neighbor search implementation selected by the simulation settings
std::unique_ptr<NeighborSearchEngine> createSearchEngine(
    SearchEngineType type, float radius, std::size_t particleCount) {
    switch (type) {
        case SearchEngineType::BruteForce:
            return std::make_unique<NeighborSearchEngineBruteForce>(radius);
        case SearchEngineType::HashGrid:
            return std::make_unique<NeighborSearchEngineHashGrid>(radius, particleCount);
    }
    throw std::invalid_argument("Unknown neighbor search engine type");
}

} // namespace

// initialize solver with particles
PBFSolver::PBFSolver(const float density, const std::vector<Particle>& initialParticles, SimulationParams params)
    : restDensity(density),
    numParticles(initialParticles.size()),
    particles(initialParticles),
    positions(numParticles, glm::vec3(0.0f)),
    velocity(numParticles, glm::vec3(0.0f)),
    masses(numParticles, 0.0f),
    predictPositions(numParticles, glm::vec3(0.0f)),
    deltaPositions(numParticles, glm::vec3(0.0f)),
    vorticity(numParticles, glm::vec3(0.0f)),
    xsphVelocityCorrection(numParticles, glm::vec3(0.0f)),
    lamda(numParticles, 0.0f),
    density(numParticles, 0.0f),
    constraintDensity(numParticles, 0.0f),
    params(params),
    searchEngine(createSearchEngine(params.searchEngineType, params.kernelRadius, numParticles))
{
    std::cout<< "Initialized solver with " << particles.size() << " particles" << std::endl;
    // copy particles position into solver's position array
    for (std::size_t i = 0; i < numParticles; i++) {
        positions[i] = particles[i].position;
        velocity[i] = particles[i].velocity;
        masses[i] = particles[i].mass;
    }
}


// execute simulation one step
void PBFSolver::step(float dt, const ColliderSet& colliders) {
    if (!std::isfinite(dt) || dt <= 0.0f) {
        throw std::runtime_error("PBFSolver::step: dt is not positive");
    }

    // clean history
    predictPositions.resize(particles.size());
    lamda.resize(particles.size());
    density.resize(particles.size());
    constraintDensity.resize(particles.size());
    vorticity.assign(particles.size(), glm::vec3(0.0f));
    xsphVelocityCorrection.assign(particles.size(), glm::vec3(0.0f));

    std::size_t iteration = 0;

    // for all particles predict new positions
    for (std::size_t i = 0; i < numParticles; i++) {
        // apply forces v_i <= v_i + dt * f(x_i)
        velocity[i] = velocity[i] + dt * params.gravity;
        const glm::vec3 predicted = positions[i] + dt * velocity[i];
        // resolve contacts before using the predicted positions to build neighbors
        predictPositions[i] = colliders.projectPosition(positions[i], predicted, collisionRng);
    }

    deltaPositions.resize(particles.size());
    const float restDensityInv = 1.0f / restDensity;
    const float h = params.kernelRadius;

    // find neighboring particles
    searchEngine->runSearch(predictPositions);

    while (iteration < params.numInteration) {

        // estimate density and solve each density constraint.
        for (std::size_t i = 0; i < numParticles; ++i) {
            const glm::vec3& position = predictPositions[i];
            const auto& neighbors = searchEngine->getNeighbors(i);
            // the neighbor search excludes the particle itself.
            float particleDensity = masses[i] * poly6Kernel(glm::vec3(0.0f), h);
            float squaredGradientSum = 0.0f;
            glm::vec3 centerGradient(0.0f);

            for (const std::size_t j : neighbors) {
                const glm::vec3 offset = position - predictPositions[j];
                const float mass = masses[j];
                particleDensity += mass * poly6Kernel(offset, h);

                const glm::vec3 gradient = (mass * restDensityInv) * spikeyKernelGradient(offset, h);
                centerGradient += gradient;
                squaredGradientSum += glm::dot(gradient, gradient);
            }

            density[i] = particleDensity;
            constraintDensity[i] = particleDensity * restDensityInv - 1.0f;
            // all fluid particles have the same mass.
            const float gradientSquaredSum = squaredGradientSum + glm::dot(centerGradient, centerGradient);
            const float denominator = gradientSquaredSum / masses[i] + params.epsilon_cfm;
            lamda[i] = -constraintDensity[i] / denominator;
        }

        // compute all corrections before updating any predicted position.
        for (std::size_t i = 0; i < numParticles; ++i) {
            const glm::vec3& position = predictPositions[i];
            const auto& neighbors = searchEngine->getNeighbors(i);
            glm::vec3 correction(0.0f);
            for (const std::size_t j : neighbors) {
                // add an artificial pressure
                const glm::vec3& offset = position - predictPositions[j];
                const glm::vec3 delta_q = params.coeff_delta_q * params.kernelRadius * glm::vec3(0.0f, 1.0f, 0.0f);
                const float numerator = poly6Kernel(offset, params.kernelRadius);
                const float denominator = poly6Kernel(delta_q, params.kernelRadius);

                float s_corr = 0.0f;
                if (params.useArtificialPressure) {
                    s_corr = - params.s_corr_k * std::pow(( numerator / denominator), params.s_corr_n);
                }

                const float scale = lamda[i] + lamda[j] +s_corr;
                correction += scale * spikeyKernelGradient(position - predictPositions[j], h);
            }
            deltaPositions[i] = restDensityInv * correction;
        }

        // apply the Jacobi correction, then resolve particle-solid contacts.
        for (std::size_t i = 0; i < numParticles; ++i) {
            predictPositions[i] = colliders.projectPosition(
                predictPositions[i], predictPositions[i] + deltaPositions[i], collisionRng);
        }
        ++iteration;
    }

    // update velocity
    for (std::size_t i = 0; i < numParticles; i++) {
        velocity[i] = params.damping * (predictPositions[i] - positions[i]) / dt;
    }

    // vorticity confinement
    if (params.useVortivityConfinement && params.numInteration > 0) {
        // update vorticity
        for (std::size_t i = 0; i < numParticles; i++) {
            // calculate vorticity
            const auto& neighbors = searchEngine->getNeighbors(i);
            for (const std::size_t j : neighbors) {
                const glm::vec3 offset = predictPositions[i] - predictPositions[j];
                glm::vec3 velocityDiff = velocity[j] - velocity[i];
                glm::vec3 gradient = - (masses[i] * restDensityInv) * spikeyKernelGradient(offset, params.kernelRadius);
                vorticity[i] += glm::cross(velocityDiff, gradient);
            }
        }

        // update vorticity gradient and force
        for (int i = 0; i < particles.size(); i++) {
            glm::vec3 vorticityGradient(0.0f);
            // calculate vorticity
            const auto& neighbors = searchEngine->getNeighbors(i);
            for (const std::size_t j : neighbors) {
                const glm::vec3 offset = predictPositions[i] - predictPositions[j];
                float vorticityDiff = glm::length(vorticity[j]) - glm::length(vorticity[i]);
                glm::vec3 gradient = (masses[i] * restDensityInv) * spikeyKernelGradient(offset, params.kernelRadius);
                float coeff = masses[i] / density[j];
                vorticityGradient += 2.0f * coeff * vorticityDiff * gradient;
            }

            if (glm::dot(vorticityGradient, vorticityGradient) > 1e-9) {
                vorticityGradient = glm::normalize(vorticityGradient);
                glm::vec3 forceVelocity = glm::cross(vorticityGradient, vorticity[i]);
                velocity[i] += forceVelocity / masses[i] * dt;
            }
        }
    }

    // XSPH
    if (params.useXSPH) {
        for (std::size_t i = 0; i < numParticles; i++) {
            const auto& neighbors = searchEngine->getNeighbors(i);
            for (const std::size_t j : neighbors) {
                const glm::vec3 offset = predictPositions[i] - predictPositions[j];
                glm::vec3 velocityDiff = velocity[j]- velocity[i];
                xsphVelocityCorrection[i] += velocityDiff * poly6Kernel(offset, params.kernelRadius);
            }
        }
        for (int i = 0; i < particles.size(); i++) {
            velocity[i] += params.xsph_c * xsphVelocityCorrection[i];
        }
    }

    // update position and rewrite datas to particles
    for (std::size_t i = 0; i < numParticles; i++) {
        positions[i] = predictPositions[i];
        particles[i].position = positions[i];
        particles[i].velocity = velocity[i];
    }
    hasStepData = true;

}


// restore a snapshot with the original particle count
void PBFSolver::setParticles(const std::vector<Particle>& newParticles) {
    std::cout<< "Reset solver with " << particles.size() << " particles" << std::endl;
    if (newParticles.size() != numParticles) {
        throw std::invalid_argument("Reset requires the solver's original particle count");
    }
    particles = newParticles;
    collisionRng.seed(collisionSeed);
    hasStepData = false;
    for (std::size_t i = 0; i < numParticles; i++) {
        positions[i] = particles[i].position;
        velocity[i] = particles[i].velocity;
        masses[i] = particles[i].mass;
    }
}


// return the latest particle positions and velocities
const std::vector<Particle>& PBFSolver::getParticles() const {
    return particles;
}

// write the requested per-particle values when they are available
bool PBFSolver::readDebugValues(DebugMode mode, std::vector<float>& values) const {
    if (mode == DebugMode::Velocity) {
        values.resize(particles.size());
        for (std::size_t i = 0; i < particles.size(); ++i) {
            values[i] = glm::length(particles[i].velocity);
        }
        return true;
    }

    if (!hasStepData) {
        return false;
    }

    const auto writeMagnitudes = [&values](const std::vector<glm::vec3>& vectors, float scale) {
        values.resize(vectors.size());
        for (std::size_t i = 0; i < vectors.size(); ++i) {
            values[i] = scale * glm::length(vectors[i]);
        }
    };

    switch (mode) {
        case DebugMode::LocalDensity:
            if (params.numInteration == 0) return false;
            values = density;
            return true;
        case DebugMode::Vorticity:
            if (!params.useVortivityConfinement || params.numInteration == 0) return false;
            writeMagnitudes(vorticity, 1.0f);
            return true;
        case DebugMode::Correction:
            if (params.numInteration == 0) return false;
            // measure the final Jacobi correction before resolving collisions
            writeMagnitudes(deltaPositions, 1.0f / params.kernelRadius);
            return true;
        case DebugMode::Lambda:
            if (params.numInteration == 0) return false;
            values = lamda;
            return true;
        case DebugMode::XSPHCorrection:
            if (!params.useXSPH) return false;
            writeMagnitudes(xsphVelocityCorrection, std::abs(params.xsph_c));
            return true;
        case DebugMode::InitialHeight:
        case DebugMode::Velocity:
            return false;
    }
    return false;
}
