#pragma once

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <limits>
#include <string>
#include <type_traits>
#include <vector>

#include "core/SimulationManager.hpp"

struct SimulationPanelState {
    SimulationParams rebuildSettings;
    std::string error;
};

// edit an enum using the labels in the same order as its values
template <typename Enum, std::size_t N>
bool ComboEnum(const char* label, Enum& value,
               const std::array<const char*, N>& names) {
    static_assert(std::is_enum_v<Enum>, "Enum expected");

    int index = static_cast<int>(value);
    bool changed = ImGui::Combo(label, &index,
                                names.data(), static_cast<int>(N));
    if (changed)
        value = static_cast<Enum>(index);
    return changed;
}

// control the current simulation and stage changes that require rebuilding
inline void testWindow(SimulationManager& manager, SimulationPanelState& panel) {
    if (!ImGui::Begin("Simulation Manager")) {
        ImGui::End();
        return;
    }

    if (manager.isPaused()) {
        if (ImGui::Button("Resume")) {
            manager.setPause(false);
        }
        ImGui::SameLine();
        if (ImGui::Button("Single Step")) {
            manager.oneStepRequest();
        }
    } else if (ImGui::Button("Pause")) {
        manager.setPause(true);
    }
    ImGui::SameLine();
    if (ImGui::Button("Restart")) {
        manager.reset();
        panel.error.clear();
    }

    SimulationParams active = manager.getParams();
    bool changed = ImGui::Checkbox("Artificial Pressure", &active.useArtificialPressure);
    ImGui::SameLine();
    changed |= ImGui::Checkbox("Vorticity Confinement", &active.useVorticityConfinement);
    ImGui::SameLine();
    changed |= ImGui::Checkbox("XSPH", &active.useXSPH);

    int iterations = static_cast<int>(std::min<std::size_t>(active.numIteration, std::numeric_limits<int>::max()));
    if (ImGui::InputInt("Iterations in solver", &iterations)) {
        active.numIteration = static_cast<std::size_t>(std::max(0, iterations));
        changed = true;
    }

    changed |= ComboEnum("Timestep Mode", active.timeStepMode, TimeStepModeNames);
    changed |= ImGui::InputFloat("Fixed Time Step", &active.fixedTimeStep);
    changed |= ImGui::InputFloat("Container Width Cycle Duration", &active.containerWidthCycleDuration);
    changed |= ImGui::InputFloat("ε CFM", &active.epsilon_cfm);
    changed |= ImGui::InputFloat("Damping", &active.damping);
    changed |= ImGui::InputFloat("Smoothing Kernel Coeff", &active.s_corr_k);
    changed |= ImGui::InputInt("SM. Power", &active.s_corr_n);
    changed |= ImGui::InputFloat("SM. Δq", &active.coeff_delta_q);
    changed |= ImGui::InputFloat("XSPH Visc.", &active.xsph_c);

    ImGui::SeparatorText("Rendering");
    changed |= ImGui::InputFloat("Display Particle Radius", &active.particleRadius);
    changed |= ComboEnum("Debug Mode", active.debugMode, DebugModeNames);
    changed |= ComboEnum("Rendering Method", active.renderType, RenderTypeNames);

    if (changed) {
        try {
            manager.updateRuntimeParams(active);
            panel.error.clear();
        } catch (const std::exception& error) {
            panel.error = error.what();
        }
    }

    ImGui::SeparatorText("OpenMP");
    const bool openMPAvailable = SimulationManager::isOpenMPAvailable();
    bool openMPEnabled = manager.isOpenMPEnabled();
    int openMPThreads = openMPAvailable ? manager.getOpenMPThreadCount() : 1;
    const int maxOpenMPThreads = std::max(openMPThreads, SimulationManager::getOpenMPProcessorCount());

    ImGui::BeginDisabled(!openMPAvailable);
    if (ImGui::Checkbox("Enable OpenMP", &openMPEnabled)) {
        manager.setOpenMPEnabled(openMPEnabled);
    }
    if (ImGui::SliderInt("Threads when enabled", &openMPThreads, 1, maxOpenMPThreads, "%d",
                         ImGuiSliderFlags_AlwaysClamp)) {
        manager.setOpenMPThreadCount(openMPThreads);
    }
    ImGui::EndDisabled();
    if (!openMPAvailable) {
        ImGui::TextDisabled("Build with PBF_ENABLE_OPENMP=ON to use these controls.");
    }

    ImGui::SeparatorText("Particle Sampling and Search");
    auto& draft = panel.rebuildSettings;
    ComboEnum("Particle Sampling Mode", draft.particleSamplingMode, ParticleSamplingModeNames);
    if (draft.particleSamplingMode == ParticleSamplingMode::BySpacing) {
        ImGui::InputFloat("Particle Spacing", &draft.particleSpacing);
    } else {
        int count = static_cast<int>(std::min<std::size_t>(draft.particleCount, std::numeric_limits<int>::max()));
        if (ImGui::InputInt("Particle Count", &count)) {
            draft.particleCount = static_cast<std::size_t>(std::max(0, count));
        }
    }
    ComboEnum("Search Method", draft.searchEngineType, SearchEngineTypeNames);
    ImGui::InputFloat("Kernel Radius", &draft.kernelRadius);

    const bool pending = draft.particleSamplingMode != active.particleSamplingMode ||
                         draft.particleSpacing != active.particleSpacing ||
                         draft.particleCount != active.particleCount ||
                         draft.searchEngineType != active.searchEngineType ||
                         draft.kernelRadius != active.kernelRadius;
    if (pending) {
        ImGui::TextUnformatted("Sampling or search changes are pending.");
    }
    ImGui::BeginDisabled(!pending);
    if (ImGui::Button("Apply & Rebuild")) {
        // keep the live settings and replace only those that require a new solver
        SimulationParams requested = manager.getParams();
        requested.particleSamplingMode = draft.particleSamplingMode;
        requested.particleSpacing = draft.particleSpacing;
        requested.particleCount = draft.particleCount;
        requested.searchEngineType = draft.searchEngineType;
        requested.kernelRadius = draft.kernelRadius;
        try {
            manager.recreateSimulation(requested);
            panel.error.clear();
        } catch (const std::exception& error) {
            panel.error = error.what();
        }
    }
    ImGui::EndDisabled();
    ImGui::Text("Active particles: %zu", manager.getParticles().size());
    if (!panel.error.empty()) {
        ImGui::TextWrapped("%s", panel.error.c_str());
    }

    ImGui::End();
}

// show the current frame rate and frame time history
inline void showStats(const std::vector<float>& frametimes, int offset) {
    ImGui::Begin("Stats");

    ImGuiIO& io = ImGui::GetIO();

    ImGui::Text("FPS: %.1f (%.2f ms/frame)", io.Framerate, 1000.0f / io.Framerate);

    ImGui::PlotLines(
        "##Frametimes",
        frametimes.data(),
        (int)frametimes.size(),
        offset,
        nullptr,
        0.0f, 100.f,
        ImVec2(-1, 80));

    ImGui::End();
}