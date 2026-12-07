#pragma once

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

DebugDisplay debugDisplay(DebugMode mode, float restDensity, float initialFluidHeight);
