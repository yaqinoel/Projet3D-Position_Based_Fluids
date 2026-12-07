#include "SimulationDebug.hpp"

// choose the label and color range for the selected debug mode
DebugDisplay debugDisplay(DebugMode mode, float restDensity, float initialFluidHeight) {
    switch (mode) {
        case DebugMode::InitialHeight:
            return {"Initial height", 0.0f, initialFluidHeight};
        case DebugMode::LocalDensity:
            return {"Density", 0.3f * restDensity, 1.3f * restDensity, true};
        case DebugMode::Velocity:
            return {"Speed", 0.0f, 5.0f};
        case DebugMode::Correction:
            return {"Final Jacobi correction / h", 0.0f, 0.1f};
        case DebugMode::Vorticity:
            return {"Vorticity", 0.0f, 25.0f};
        case DebugMode::Lambda:
            return {"Lambda", -0.002f, 0.002f, true};
        case DebugMode::XSPHCorrection:
            return {"XSPH velocity correction", 0.0f, 0.5f};
    }
    return {"Unknown field", 0.0f, 1.0f};
}
