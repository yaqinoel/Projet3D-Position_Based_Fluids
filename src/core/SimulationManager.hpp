#pragma once

#include <map>

#include "PBFSolver.hpp"
#include "SimulationDebug.hpp"

#include "SimulationParams.hpp"
#include "SimulationScene.hpp"

struct RunningScene {
    RunningScene(SimulationScene definition, const SimulationParams& params);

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
    void applyScene(SimulationScene scene);
    void reset();
    void updateSimulation(float dt);
    const std::vector<Particle>& getParticles() const;
    const ColliderSet& getColliders() const;
    void togglePause();
    void oneStepRequest();
    const std::vector<float>* getDebugValues(DebugMode mode);

private:
    void advanceColliderScale(double dt);

    bool isPaused = true;
    bool stepRequested = false;
    double colliderScaleCycleTime = 0.0;
    SimulationParams params;
    RunningScene running;
    std::map<DebugMode, DebugFieldData> debugFields;
};
