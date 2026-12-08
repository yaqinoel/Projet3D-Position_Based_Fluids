#pragma once

#include <array>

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

constexpr std::array<const char*, 7> DebugModeNames{
    "Initial Height",
    "Velocity",
    "Local Density",
    "Vorticity",
    "Correction",
    "Lambda",
    "XSPH Correction",
};

struct DebugDisplay {
    const char* label;
    float minValue;
    float maxValue;
    bool diverging = false;
};

DebugDisplay debugDisplay(DebugMode mode, const Fluids& fluid);
