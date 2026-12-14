#pragma once

#include <array>
#include <glm/vec3.hpp>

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

enum class DebugColorScale {
    Linear,
    Magnitude,
    Centered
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
    DebugColorScale colorScale = DebugColorScale::Magnitude;
    glm::vec3 minColor{0.0f, 0.20f, 1.0f};
    glm::vec3 lowerMidColor{0.0f, 1.0f, 1.0f};
    glm::vec3 midColor{0.0f, 1.0f, 0.0f};
    glm::vec3 upperMidColor{1.0f, 1.0f, 0.0f};
    glm::vec3 maxColor{1.0f, 0.0f, 0.0f};
    glm::vec3 missingColor{0.75f, 0.78f, 0.81f};
    glm::vec3 invalidColor{1.0f, 0.0f, 1.0f};
};

DebugDisplay debugDisplay(DebugMode mode, float restDensity, float initialFluidHeight);
