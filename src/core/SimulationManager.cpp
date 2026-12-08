#include "SimulationManager.hpp"

#include <cmath>
#include <glm/gtc/constants.hpp>
#include <memory>
#include <utility>

// initial simulation manager by scene
SimulationManager::SimulationManager(SimulationScene scene, SimulationParams settings)
    : params(settings),
      simulationScene(std::move(scene)),
      initialParticles(simulationScene.fluids.createParticles(params)),
      solver(simulationScene.fluids.getDensity(), initialParticles, simulationScene.container, params) {
}

// reset all particles in solver to initial state
void SimulationManager::reset() {
    solver.setParticles(initialParticles);
    for (auto& entry : debugFields) {
        entry.second.valid = false;
    }
    solver.setContainer(simulationScene.container);
    containerWidthCycleTime = 0.0;
    paused = true;
    stepRequested = false;
}

void SimulationManager::recreateSimulation(SimulationScene scene, SimulationParams settings) {
    std::destroy_at(this);
    std::construct_at(this, std::move(scene), settings);
}

// execute simulation
void SimulationManager::updateSimulation(float /*frameDt*/) {
    if (paused && !stepRequested) {
        return;
    }

    const float dt = params.fixedTimeStep;

    // change container shape by the time
    const double duration = params.containerWidthCycleDuration;
    if (duration > 0.0) {
        containerWidthCycleTime = std::fmod(containerWidthCycleTime + dt, duration);
        const double phase = glm::two_pi<double>() * containerWidthCycleTime / duration;
        const float widthScale = static_cast<float>(1.0 + 0.5 * (1.0 - std::cos(phase)));

        BoxContainer container = simulationScene.container;
        container.halfSize.x *= widthScale;
        solver.setContainer(container);
    }

    solver.step(dt);
    for (auto& [mode, field] : debugFields) {
        if (mode != DebugMode::InitialHeight) {
            field.valid = false;
        }
    }
    stepRequested = false;
}

// return all particles, but just can be read
const std::vector<Particle>& SimulationManager::getParticles() const {
    return solver.getParticles();
}

const BoxContainer& SimulationManager::getContainer() const {
    return solver.getContainer();
}

// set one step execution request
void SimulationManager::oneStepRequest() {
    paused = true;
    stepRequested = true;
}

const std::vector<float>* SimulationManager::getDebugValues(DebugMode mode) {
    auto& field = debugFields[mode];
    if (field.valid) {
        return &field.values;
    }

    if (mode == DebugMode::InitialHeight) {
        const float bottomY = simulationScene.fluids.getInitialShapeBottomY();
        field.values.resize(initialParticles.size());
        for (std::size_t i = 0; i < initialParticles.size(); ++i) {
            field.values[i] = initialParticles[i].position.y - bottomY;
        }
        field.valid = true;
    } else {
        field.valid = solver.readDebugValues(mode, field.values);
    }
    return field.valid ? &field.values : nullptr;
}
