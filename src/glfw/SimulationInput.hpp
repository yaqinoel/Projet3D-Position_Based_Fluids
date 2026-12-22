#pragma once

#include <vector>

struct GLFWwindow;
class SimulationManager;
class Shader;

struct InputContext {
    SimulationManager& simulation;
    std::vector<Shader*> shaders;
};

void bindSimulationInput(GLFWwindow* window, InputContext& ctx);