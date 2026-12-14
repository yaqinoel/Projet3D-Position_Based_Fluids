#pragma once

#include <map>
#include <memory>

#include "PBFSolver.hpp"
#include "SimulationDebug.hpp"
#include "SimulationParams.hpp"
#include "SimulationScene.hpp"

struct RunningScene {
    RunningScene(SimulationScene definition, const SimulationParams& params);
    RunningScene(SimulationScene definition, const SimulationParams&& params) = delete;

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

    // keep the settings at a stable address for the running solver
    SimulationManager(const SimulationManager&) = delete;
    SimulationManager& operator=(const SimulationManager&) = delete;
    SimulationManager(SimulationManager&&) = delete;
    SimulationManager& operator=(SimulationManager&&) = delete;
    void applyScene(SimulationScene scene);
    void reset();
    void recreateSimulation(SimulationScene scene, SimulationParams settings);
    void updateSimulation(float dt);
    const std::vector<Particle>& getParticles() const;
    inline void togglePause() { paused = !paused; }
    inline const bool isPaused() const { return paused; }
    inline void setPause(bool p) { paused = p; }
    const ColliderSet& getColliders() const;
    void oneStepRequest();
    const std::vector<float>* getDebugValues(DebugMode mode);

    [[nodiscard]] static bool isOpenMPAvailable();
    [[nodiscard]] bool isOpenMPEnabled() const;
    [[nodiscard]] int getOpenMPThreadCount() const;
    void setOpenMPEnabled(bool enabled);
    void setOpenMPThreadCount(int threadCount);

private:
    void advanceColliderScale(double dt);
    void applyOpenMPSettings() const;

    bool paused = true;
    bool stepRequested = false;
    double colliderScaleCycleTime = 0.0;
    SimulationParams params;
    std::unique_ptr<RunningScene> running;
    std::map<DebugMode, DebugFieldData> debugFields;
};
