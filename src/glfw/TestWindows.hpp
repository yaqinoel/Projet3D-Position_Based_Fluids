#include <imgui.h>
#include <iostream>

#include "core/SimulationManager.hpp"

inline void testWindow(SimulationManager& simulation_manager) {
    ImGui::Begin("test");
    if (ImGui::Button("test")) {
        std::cout << "bip ! :)" << std::endl;
    }
    ImGui::End();
}
