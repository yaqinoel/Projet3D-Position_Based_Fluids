#include "SimulationDebug.hpp"

#include <glm/common.hpp>

// choose the label and color range for the selected debug mode
DebugDisplay debugDisplay(DebugMode mode, float restDensity, float initialFluidHeight) {
    switch (mode) {
        case DebugMode::InitialHeight: {
            const glm::vec3 low{0.25f, 0.47f, 0.93f};
            const glm::vec3 high{0.59f, 0.96f, 1.0f};
            return {"Initial height", 0.0f, initialFluidHeight, DebugColorScale::Linear,
                    low, glm::mix(low, high, 0.25f), glm::mix(low, high, 0.5f),
                    glm::mix(low, high, 0.75f), high};
        }
        case DebugMode::LocalDensity:
            return {"Density", 0.7f * restDensity, 1.3f * restDensity, DebugColorScale::Centered};
        case DebugMode::Velocity:
            return {"Speed", 0.0f, 5.0f};
        case DebugMode::Correction:
            return {"Final Jacobi correction / h", 0.0f, 0.015f};
        case DebugMode::Vorticity:
            return {"Vorticity", 0.0f, 15.0f};
        case DebugMode::Lambda:
            return {"Lambda", -0.005f, 0.005f, DebugColorScale::Centered};
        case DebugMode::XSPHCorrection:
            return {"XSPH velocity correction", 0.0f, 0.005f};
    }
    return {"Unknown field", 0.0f, 1.0f};
}
