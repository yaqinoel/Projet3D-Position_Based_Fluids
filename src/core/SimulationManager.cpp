#include "SimulationManager.hpp"

#include <cmath>
#include <utility>

#include <glm/gtc/constants.hpp>

// sample the initial state and build a solver for this scene
RunningScene::RunningScene(
    SimulationScene definition, const SimulationParams& params)
    : scene(std::move(definition)),
      initialParticles(scene.createInitialParticles(params)),
      activeColliders(scene.getColliders()),
      solver(scene.getRestDensity(), initialParticles, params) {
    scene.initialFluidBounds(fluidBounds);
}

// initialize the manager with its first scene and settings
SimulationManager::SimulationManager(SimulationScene scene, SimulationParams settings)
    : params(settings), running(std::move(scene), params) {}

// replace the running scene and pause at its initial state
void SimulationManager::applyScene(SimulationScene scene) {
    // initialize the replacement before changing the active scene
    RunningScene next(std::move(scene), params);
    running = std::move(next);
    debugFields.clear();
    containerWidthCycleTime = 0.0;
    isPaused = true;
    stepRequested = false;
}

// restore the initial particles, colliders, and simulation clock
void SimulationManager::reset() {
    running.solver.setParticles(running.initialParticles);
    for (auto& entry : debugFields) {
        entry.second.valid = false;
    }
    running.activeColliders = running.scene.getColliders();
    containerWidthCycleTime = 0.0;
    isPaused = true;
    stepRequested = false;
}

// advance the simulation when running or when a single step is requested
void SimulationManager::updateSimulation(float /*frameDt*/) {
    if (isPaused && !stepRequested) {
        return;
    }

    const float dt = params.fixedTimeStep;
    const float subdt = dt / params.num_substeps;

    // change container shape by the time
    // const double duration = params.containerWidthCycleDuration;
    // if (duration > 0.0 && !running.activeColliders.boxContainers.empty()) {
    //     containerWidthCycleTime = std::fmod(containerWidthCycleTime + dt, duration);
    //     const double phase = glm::two_pi<double>() * containerWidthCycleTime / duration;
    //     const float widthScale = static_cast<float>(1.0 + 0.5 * (1.0 - std::cos(phase)));
    //
    //     // animate the first closed box relative to its original width
    //     const auto& initialBox = running.scene.getColliders().boxContainers.front();
    //     running.activeColliders.boxContainers.front().halfSize.x = initialBox.halfSize.x * widthScale;
    // }

    for (int i = 0; i < params.num_substeps; i++) {
        running.solver.step(subdt, running.activeColliders);
    }
    for (auto& [mode, field] : debugFields) {
        if (mode != DebugMode::InitialHeight) {
            field.valid = false;
        }
    }
    stepRequested = false;
}

// return the current particles for rendering
const std::vector<Particle>& SimulationManager::getParticles() const {
    return running.solver.getParticles();
}

// return the current collider poses used by the solver
const ColliderSet& SimulationManager::getColliders() const {
    return running.activeColliders;
}

// toggle pause state
void SimulationManager::togglePause() {
    isPaused = !isPaused;
}


// set one step execution request
void SimulationManager::oneStepRequest() {
    isPaused = true;
    stepRequested = true;
}

// read and cache the requested debug field for the current state
const std::vector<float>* SimulationManager::getDebugValues(DebugMode mode) {
    auto& field = debugFields[mode];
    if (field.valid) {
        return &field.values;
    }

    if (mode == DebugMode::InitialHeight) {
        const float bottomY = running.fluidBounds.min.y;
        field.values.resize(running.initialParticles.size());
        for (std::size_t i = 0; i < running.initialParticles.size(); ++i) {
            field.values[i] = running.initialParticles[i].position.y - bottomY;
        }
        field.valid = true;
    } else {
        field.valid = running.solver.readDebugValues(mode, field.values);
    }
    return field.valid ? &field.values : nullptr;
}
