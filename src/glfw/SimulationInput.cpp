#include "SimulationInput.hpp"
#include "SimulationManager.hpp"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <imgui.h>

// key call back function
void onSimulationKey(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }

    if (ImGui::GetCurrentContext() && ImGui::GetIO().WantCaptureKeyboard) {
        return;
    }

    auto& simulation = *static_cast<SimulationManager*>(glfwGetWindowUserPointer(window));

    switch (key) {
        case GLFW_KEY_SPACE:    // change pause state
            simulation.togglePause();
            break;
        case GLFW_KEY_R:    // reset simulation
            simulation.reset();
            break;
        case GLFW_KEY_P:    // one step execution
            simulation.oneStepRequest();
            break;
        default:
            return;
    }

}


// bind key call back
void bindSimulationInput(GLFWwindow* window, SimulationManager& simulation) {
    glfwSetWindowUserPointer(window, &simulation);
    glfwSetKeyCallback(window, onSimulationKey);
}