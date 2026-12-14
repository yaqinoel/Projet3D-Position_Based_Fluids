#pragma once

#include <map>
#include <memory>

#include "PBFSolver.hpp"
#include "SimulationDebug.hpp"
#include "SimulationParams.hpp"
#include "SimulationScene.hpp"

struct RunningScene {
    RunningScene(SimulationScene definition, SimulationParams settings);
    RunningScene(const RunningScene&) = delete;
    RunningScene& operator=(const RunningScene&) = delete;

    SimulationParams params;
    SimulationScene scene;
    std::vector<Particle> initialParticles;
    ColliderSet activeColliders;
    PBFSolver solver;
    Aabb fluidBounds;
};

struct DebugFieldData {
    std::vector<float> values;
    bool valid = false;
};

class SimulationManager {
public:
    explicit SimulationManager(SimulationScene scene, SimulationParams settings);

    SimulationManager(const SimulationManager&) = delete;
    SimulationManager& operator=(const SimulationManager&) = delete;
    SimulationManager(SimulationManager&&) = delete;
    SimulationManager& operator=(SimulationManager&&) = delete;
    void applyScene(SimulationScene scene);
    void reset();
    void recreateSimulation(SimulationParams settings);
    void recreateSimulation(SimulationScene scene, SimulationParams settings);
    [[nodiscard]] SimulationParams getParams() const;
    void updateRuntimeParams(SimulationParams settings);
    void updateSimulation(float dt);
    const std::vector<Particle>& getParticles() const;
    void togglePause();
    [[nodiscard]] bool isPaused() const { return paused; }
    void setPause(bool pause);
    const ColliderSet& getColliders() const;
    void oneStepRequest();
    const std::vector<float>* getDebugValues(DebugMode mode);
    [[nodiscard]] DebugDisplay getDebugDisplay(DebugMode mode) const;

    [[nodiscard]] static bool isOpenMPAvailable();
    [[nodiscard]] static int getOpenMPProcessorCount();
    [[nodiscard]] bool isOpenMPEnabled() const;
    [[nodiscard]] int getOpenMPThreadCount() const;
    void setOpenMPEnabled(bool enabled);
    void setOpenMPThreadCount(int threadCount);

private:
    void advanceColliderScale(double dt);
    void advanceSimulation(float dt);
    void applyOpenMPSettings() const;
    void resetClock();

    bool paused = true;
    bool stepRequested = false;
    double colliderScaleCycleTime = 0.0;
    double fixedTimeAccumulator = 0.0;
    std::unique_ptr<RunningScene> running;
    std::map<DebugMode, DebugFieldData> debugFields;
};
