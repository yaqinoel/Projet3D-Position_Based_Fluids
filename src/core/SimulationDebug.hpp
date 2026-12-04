#pragma once

class Fluids;

enum class DebugMode {
    InitialHeight,
    Velocity,
    LocalDensity,
    Vorticity,
    Correction,
    Lambda,
    XSPHCorrection
};

struct DebugDisplay {
    const char* label;
    float minValue;
    float maxValue;
    bool diverging = false;
};

DebugDisplay debugDisplay(DebugMode mode, const Fluids& fluid);
