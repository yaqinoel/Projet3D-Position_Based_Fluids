#pragma once

#include <map>

#include "PBFSolver.hpp"
#include "SimulationDebug.hpp"
#include "SimulationParams.hpp"
#include "SimulationScene.hpp"

class SimulationManager {
   public:
    explicit SimulationManager(SimulationScene scene, SimulationParams settings);
    void reset();
    void recreateSimulation(SimulationScene scene, SimulationParams settings);
    void updateSimulation(float dt);
    const std::vector<Particle>& getParticles() const;
    const BoxContainer& getContainer() const;
    inline void togglePause() { paused = !paused; }
    inline const bool isPaused() const { return paused; }
    inline void setPause(bool p) { paused = p; }
    void oneStepRequest();
    const std::vector<float>* getDebugValues(DebugMode mode);

   private:
    struct DebugFieldData {
        std::vector<float> values;
        bool valid = false;
    };

    bool paused = true;
    bool stepRequested = false;
    double containerWidthCycleTime = 0.0;
    SimulationParams params;
    SimulationScene simulationScene;
    std::vector<Particle> initialParticles;  // keep all particles initial state in simulation manager
    PBFSolver solver;                        // solver as a private member
    std::map<DebugMode, DebugFieldData> debugFields;
};
