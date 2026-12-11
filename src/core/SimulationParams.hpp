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

// all simulation parameters
struct SimulationParams {
    bool useArtificialPressure = true;
    bool useVorticityConfinement = true;
    bool useXSPH = true;
    std::size_t numIteration = 3;  // iteration numbers in solver

    TimeStepMode timeStepMode = TimeStepMode::Fixed;                              // step time mode
    ParticleSamplingMode particleSamplingMode = ParticleSamplingMode::BySpacing;  // sampling mode when initialize particles
    SearchEngineType searchEngineType = SearchEngineType::HashGrid;
    DebugMode debugMode = DebugMode::Velocity;
    std::size_t particleCount = 10000;      // particle numbers when initialize particles
    glm::vec3 gravity{0.0f, -9.81f, 0.0f};  // gravity

    float particleSpacing = 0.125f;            // particle spacing when initialize particles
    float fixedTimeStep = 1.0f / 120.0f;       // simulation fixed step time
    float containerWidthCycleDuration = 2.0f;  // seconds per cycle, zero keeps the width fixed
    float kernelRadius = 0.3f;
    float epsilon_cfm = 50;
    float damping = 0.999f;
    float s_corr_k = 0.002f;
    float coeff_delta_q = 0.2f;
    float xsph_c = 1e-5;
    int s_corr_n = 4;
    float particleRadius = 0.05f;
};
