#pragma once

#include <array>
#include <cstddef>
#include <glm/vec3.hpp>

#include "SimulationDebug.hpp"

enum class TimeStepMode {
    Fixed,
    FrameDelta
};

constexpr std::array<const char*, 2> TimeStepModeNames = {
    "Fixed",
    "Frame Delta",
};

enum class ParticleSamplingMode {
    BySpacing,
    ByCount
};

constexpr std::array<const char*, 2> ParticleSamplingModeNames = {
    "By Spacing",
    "By Count",
};

enum class SearchEngineType {
    BruteForce,
    HashGrid
};

constexpr std::array<const char*, 2> SearchEngineTypeNames = {
    "Brute Force",
    "Hash Grid",
};

enum class RenderType {
    BlinnPhong,
    Depth,
    Thickness,
    Smooth,
    Noise,
    Composition
};

constexpr std::array<const char*, 6> RenderTypeNames = {
    "Blinn Phong",
    "Depth Map",
    "Thickness",
    "Smoothed",
    "Noise Map",
    "van der Laan"
};

// all simulation parameters
struct SimulationParams {
    bool useArtificialPressure = true;
    bool useVorticityConfinement = true;
    bool useXSPH = true;
    std::size_t numIteration = 2;  // iteration numbers in solver

    TimeStepMode timeStepMode = TimeStepMode::Fixed;                              // step time mode
    ParticleSamplingMode particleSamplingMode = ParticleSamplingMode::BySpacing;  // sampling mode when initialize particles
    SearchEngineType searchEngineType = SearchEngineType::HashGrid;
    DebugMode debugMode = DebugMode::LocalDensity;
    RenderType renderType = RenderType::BlinnPhong;
    std::size_t particleCount = 10000;      // particle numbers when initialize particles
    glm::vec3 gravity{0.0f, -9.81f, 0.0f};  // gravity

    float particleSpacing = 0.175f;   // particle spacing when initialize particles
    float fixedTimeStep = 1.0f / 120.0f; // simulation fixed step time
    float containerWidthCycleDuration = 0.0f; // seconds per horizontal collider scale cycle, zero disables it
    float kernelRadius = 0.3f;
    float epsilon_cfm = 1000;
    float damping = 0.999f;
    float s_corr_k = 0.002f;
    float coeff_delta_q = 0.2f;
    float xsph_c = 1e-5;
    int s_corr_n = 4;
    int num_substeps = 4;
    float particleRadius = 0.1f;
    bool useOpenMP = true;
    int openMPThreads = 8;
};
