#include <imgui.h>

#include <array>
#include <iostream>
#include <numeric>
#include <vector>

#include "core/SimulationDebug.hpp"
#include "core/SimulationManager.hpp"
#include "core/SimulationParams.hpp"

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

inline void testWindow(SimulationManager& manager, const SimulationScene& scene, SimulationParams& params) {
    ImGui::Begin("Simulation Manager");

    // Play/Pause
    if (manager.isPaused()) {
        if (ImGui::Button("Resume")) {
            manager.setPause(false);
        }
        ImGui::SameLine();
        if (ImGui::Button("Single Step")) {
            manager.oneStepRequest();
        }

    } else {
        if (ImGui::Button("Pause")) {
            manager.setPause(true);
        }
    }

    // Params
    ImGui::Checkbox("Artificial Pressure", &params.useArtificialPressure);
    ImGui::SameLine();
    ImGui::Checkbox("Vorticity Confinement", &params.useVorticityConfinement);
    ImGui::SameLine();
    ImGui::Checkbox("XSPH", &params.useXSPH);

    int numIteration = params.numIteration;
    if (ImGui::InputInt("Iterations in solver", &numIteration)) {
        params.numIteration = std::max(0, numIteration);
    }

    ComboEnum("Timestep Mode", params.timeStepMode, TimeStepModeNames);
    ComboEnum("Particle Sampling Mode", params.particleSamplingMode, ParticleSamplingModeNames);
    ComboEnum("Search Method", params.searchEngineType, SearchEngineTypeNames);
    ComboEnum("Debug Mode", params.debugMode, DebugModeNames);

    ImGui::InputFloat("Particle Spacing", &params.particleSpacing);
    ImGui::InputFloat("Fixed Time Step", &params.fixedTimeStep);
    ImGui::InputFloat("Container Width Cycle Duration", &params.containerWidthCycleDuration);
    ImGui::InputFloat("Kernel Radius", &params.kernelRadius);
    ImGui::InputFloat("ε CFM", &params.epsilon_cfm);
    ImGui::InputFloat("Damping", &params.damping);
    ImGui::InputFloat("Smoothing Kernel Coeff", &params.s_corr_k);
    ImGui::InputInt("SM. Power", &params.s_corr_n);
    ImGui::InputFloat("SM. Δq", &params.particleSpacing);
    ImGui::InputFloat("XSPH Visc.", &params.particleSpacing);
    ImGui::InputFloat("Particle Radius", &params.particleRadius);

    // Reset
    if (ImGui::Button("Restart")) {
        manager.reset();
    }
    ImGui::SameLine();
    if (ImGui::Button("Recreate Simulation")) {
        manager.recreateSimulation(scene, params);
    }

    ImGui::End();
}

inline void showStats(std::vector<float> frametimes, int offset) {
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
        ImVec2(-1, 80)
    );

    ImGui::End();
}