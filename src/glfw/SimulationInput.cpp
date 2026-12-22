#include "SimulationInput.hpp"

#include "../render/Shader.hpp"
#include "SimulationManager.hpp"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <iostream>

// key call back function
void onSimulationKey(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }

    if (ImGui::GetCurrentContext() && ImGui::GetIO().WantCaptureKeyboard) {
        return;
    }

    auto& ctx = *static_cast<InputContext*>(glfwGetWindowUserPointer(window));

    switch (key) {
        case GLFW_KEY_SPACE:  // change pause state
            ctx.simulation.togglePause();
            break;
        case GLFW_KEY_R:  // reset simulation
            ctx.simulation.reset();
            break;
        case GLFW_KEY_P:  // one step execution
            ctx.simulation.oneStepRequest();
            break;
        case GLFW_KEY_T:  // reload shader
            for (Shader* shader : ctx.shaders)
                shader->reload();
                std::cout << "Shaders reloaded!" << std::endl;
            break;
        default:
            return;
    }
}

// bind key call back
void bindSimulationInput(GLFWwindow* window, InputContext& ctx) {
    glfwSetWindowUserPointer(window, &ctx);
    glfwSetKeyCallback(window, onSimulationKey);
}