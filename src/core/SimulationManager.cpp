#include "SimulationManager.hpp"

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <utility>

#include <glm/gtc/constants.hpp>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace {

// validate settings that the solver and viewer use without rebuilding
void validateRuntimeParams(const SimulationParams& settings) {
    if (settings.num_substeps <= 0 ||
        !std::isfinite(settings.fixedTimeStep) ||
        settings.fixedTimeStep / settings.num_substeps <= 0.0f) {
        throw std::invalid_argument("Fixed time step and substep count must be positive");
    }
    if (!std::isfinite(settings.particleRadius) || settings.particleRadius <= 0.0f) {
        throw std::invalid_argument("Display particle radius must be positive");
    }
    if (!std::isfinite(settings.epsilon_cfm) || settings.epsilon_cfm <= 0.0f) {
        throw std::invalid_argument("Epsilon CFM must be positive");
    }
    if (!std::isfinite(settings.coeff_delta_q) ||
        settings.coeff_delta_q < 0.0f || settings.coeff_delta_q >= 1.0f) {
        throw std::invalid_argument("Smoothing delta q must be in [0, 1)");
    }
    if (!std::isfinite(settings.damping) || settings.damping < 0.0f ||
        !std::isfinite(settings.xsph_c) || settings.xsph_c < 0.0f ||
        !std::isfinite(settings.s_corr_k) || settings.s_corr_k < 0.0f ||
        settings.s_corr_n < 0) {
        throw std::invalid_argument("Damping, viscosity and smoothing coefficients must be non-negative");
    }
    if (!std::isfinite(settings.containerWidthCycleDuration) || settings.containerWidthCycleDuration < 0.0f) {
        throw std::invalid_argument("Container cycle duration must be non-negative");
    }
}

// validate parameters before using them to sample particles and construct the solver
SimulationParams validateSceneParams(SimulationParams settings) {
    validateRuntimeParams(settings);
    if (!std::isfinite(settings.kernelRadius) || settings.kernelRadius <= 0.0f) {
        throw std::invalid_argument("Kernel radius must be positive");
    }
    if (settings.particleSamplingMode == ParticleSamplingMode::BySpacing &&
        (!std::isfinite(settings.particleSpacing) || settings.particleSpacing <= 0.0f)) {
        throw std::invalid_argument("Particle spacing must be positive");
    }
    if (settings.particleSamplingMode == ParticleSamplingMode::ByCount && settings.particleCount == 0) {
        throw std::invalid_argument("Particle count must be positive");
    }
    if (settings.openMPThreads <= 0) {
#ifdef _OPENMP
        settings.openMPThreads = omp_get_max_threads();
#else
        settings.openMPThreads = 1;
#endif
    }
    return settings;
}

} // namespace

// sample the initial state and build a solver that references this scene's owned settings
RunningScene::RunningScene(SimulationScene definition, SimulationParams settings)
    : params(validateSceneParams(settings)),
      scene(std::move(definition)),
      initialParticles(scene.createInitialParticles(params)),
      activeColliders(scene.getColliders()),
      solver(scene.getRestDensity(), initialParticles, params) {
    scene.initialFluidBounds(fluidBounds);
}

// initialize the manager with its first scene and settings
SimulationManager::SimulationManager(SimulationScene scene, SimulationParams settings)
    : running(std::make_unique<RunningScene>(std::move(scene), settings)) {
    applyOpenMPSettings();
}

// report whether this build supports openmp
bool SimulationManager::isOpenMPAvailable() {
#ifdef _OPENMP
    return true;
#else
    return false;
#endif
}

// return the number of processors available to the openmp runtime
int SimulationManager::getOpenMPProcessorCount() {
#ifdef _OPENMP
    return omp_get_num_procs();
#else
    return 1;
#endif
}

// report whether multithreading is enabled in the settings and supported by this build
bool SimulationManager::isOpenMPEnabled() const {
    return isOpenMPAvailable() && running->params.useOpenMP;
}

// return the requested thread count for the enabled setting
int SimulationManager::getOpenMPThreadCount() const {
    return running->params.openMPThreads;
}

// change the openmp setting without resetting the current scene
void SimulationManager::setOpenMPEnabled(bool enabled) {
    running->params.useOpenMP = enabled;
    applyOpenMPSettings();
}

// store a positive thread count and apply it if enabled
void SimulationManager::setOpenMPThreadCount(int threadCount) {
    running->params.openMPThreads = std::max(1, threadCount);
    applyOpenMPSettings();
}

// apply the thread count to openmp regions started by the calling thread
void SimulationManager::applyOpenMPSettings() const {
#ifdef _OPENMP
    const auto& params = running->params;
    omp_set_num_threads(params.useOpenMP ? params.openMPThreads : 1);
#endif
}

// load a new scene with the currently applied parameters
void SimulationManager::applyScene(SimulationScene scene) {
    recreateSimulation(std::move(scene), getParams());
}

// rebuild the current scene from its original definition
void SimulationManager::recreateSimulation(SimulationParams settings) {
    recreateSimulation(running->scene, settings);
}

// build the replacement before changing the current scene or its parameters
void SimulationManager::recreateSimulation(SimulationScene scene, SimulationParams settings) {
    running = std::make_unique<RunningScene>(std::move(scene), settings);
    debugFields.clear();
    resetClock();
    applyOpenMPSettings();
}

// restore the initial particles, colliders and simulation clock
void SimulationManager::reset() {
    running->solver.setParticles(running->initialParticles);
    running->activeColliders = running->scene.getColliders();
    debugFields.clear();
    resetClock();
}

// pause at the start of a fresh simulation timeline
void SimulationManager::resetClock() {
    fixedTimeAccumulator = 0.0;
    colliderScaleCycleTime = 0.0;
    paused = true;
    stepRequested = false;
}

// return a snapshot of the parameters currently applied
SimulationParams SimulationManager::getParams() const {
    return running->params;
}

// apply runtime settings while keeping the sampling and search configuration intact
void SimulationManager::updateRuntimeParams(SimulationParams settings) {
    auto& params = running->params;
    settings.particleSamplingMode = params.particleSamplingMode;
    settings.particleSpacing = params.particleSpacing;
    settings.particleCount = params.particleCount;
    settings.searchEngineType = params.searchEngineType;
    settings.kernelRadius = params.kernelRadius;
    if (settings.openMPThreads <= 0) {
        settings.openMPThreads = params.openMPThreads;
    }

    validateRuntimeParams(settings);
    if (settings.timeStepMode != params.timeStepMode || settings.fixedTimeStep != params.fixedTimeStep) {
        fixedTimeAccumulator = 0.0;
    }
    if (settings.numIteration != params.numIteration ||
        settings.useVorticityConfinement != params.useVorticityConfinement ||
        settings.useXSPH != params.useXSPH ||
        settings.xsph_c != params.xsph_c) {
        running->solver.invalidateDebugValues();
        debugFields.clear();
    }
    params = settings;
    applyOpenMPSettings();
}

// scale each active collider from its scene transform for this substep
void SimulationManager::advanceColliderScale(double dt) {
    const double duration = running->params.containerWidthCycleDuration;
    float factor = 1.0f;
    if (duration > 0.0) {
        colliderScaleCycleTime = std::fmod(colliderScaleCycleTime + dt, duration);
        const double phase = glm::two_pi<double>() * colliderScaleCycleTime / duration;
        factor = static_cast<float>(1.0 + 0.5 * (1.0 - std::cos(phase)));
    } else if (colliderScaleCycleTime > 0.0) {
        colliderScaleCycleTime = 0.0;
    } else {
        return;
    }
    const glm::vec3 worldStretch{factor, 1.0f, factor};

    const auto setScale = [&worldStretch](auto& active, const auto& initial) {
        for (std::size_t i = 0; i < active.size(); ++i) {
            active[i].transform.worldScale = initial[i].transform.worldScale * worldStretch;
        }
    };

    const auto& initial = running->scene.getColliders();
    auto& active = running->activeColliders;
    setScale(active.planes, initial.planes);
    setScale(active.boxContainers, initial.boxContainers);
    setScale(active.sphereContainers, initial.sphereContainers);
    setScale(active.meshColliders, initial.meshColliders);
}

// advance according to elapsed time, or run one fixed step on request
void SimulationManager::updateSimulation(float frameDt) {
    // apply the policy before simulation and the following particle upload
    applyOpenMPSettings();
    const auto& params = running->params;
    if (stepRequested) {
        stepRequested = false;
        advanceSimulation(params.fixedTimeStep);
        return;
    }
    if (paused || !std::isfinite(frameDt) || frameDt <= 0.0f) {
        return;
    }
    if (params.timeStepMode == TimeStepMode::FrameDelta) {
        advanceSimulation(frameDt);
        return;
    }

    // bound catch-up work after a slow frame
    const double step = params.fixedTimeStep;
    constexpr int maxStepsPerFrame = 8;
    fixedTimeAccumulator = std::min(fixedTimeAccumulator + frameDt, step * maxStepsPerFrame);
    while (fixedTimeAccumulator >= step) {
        advanceSimulation(params.fixedTimeStep);
        fixedTimeAccumulator -= step;
    }
}

// advance one simulation step and invalidate data from the previous step
void SimulationManager::advanceSimulation(float dt) {
    const int substeps = running->params.num_substeps;
    const float subdt = dt / substeps;
    if (subdt <= 0.0f) return;
    for (int i = 0; i < substeps; ++i) {
        advanceColliderScale(subdt);
        running->solver.step(subdt, running->activeColliders);
    }
    for (auto& [mode, field] : debugFields) {
        if (mode != DebugMode::InitialHeight) {
            field.valid = false;
        }
    }
}

// return all particles, but just can be read
const std::vector<Particle>& SimulationManager::getParticles() const {
    return running->solver.getParticles();
}

// return the current collider poses used by the solver
const ColliderSet& SimulationManager::getColliders() const {
    return running->activeColliders;
}

// toggle the current pause state
void SimulationManager::togglePause() {
    setPause(!paused);
}

// keep elapsed time from a previous run out of the next one
void SimulationManager::setPause(bool pause) {
    if (paused != pause) {
        fixedTimeAccumulator = 0.0;
    }
    paused = pause;
}

// set one step execution request
void SimulationManager::oneStepRequest() {
    setPause(true);
    stepRequested = true;
}

// build the color range from the same scene that owns the simulation data
DebugDisplay SimulationManager::getDebugDisplay(DebugMode mode) const {
    const auto& bounds = running->fluidBounds;
    return debugDisplay(mode, running->scene.getRestDensity(), bounds.max.y - bounds.min.y);
}

// return a cached debug field for the selected mode
const std::vector<float>* SimulationManager::getDebugValues(DebugMode mode) {
    auto& field = debugFields[mode];
    if (field.valid) {
        return &field.values;
    }

    if (mode == DebugMode::InitialHeight) {
        const float bottomY = running->fluidBounds.min.y;
        field.values.resize(running->initialParticles.size());
        for (std::size_t i = 0; i < running->initialParticles.size(); ++i) {
            field.values[i] = running->initialParticles[i].position.y - bottomY;
        }
        field.valid = true;
    } else {
        field.valid = running->solver.readDebugValues(mode, field.values);
    }
    return field.valid ? &field.values : nullptr;
}
