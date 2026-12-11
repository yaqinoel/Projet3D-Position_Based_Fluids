#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <imgui/imgui.h>

#include <cstdlib>
#include <glm/geometric.hpp>
#include <glm/gtc/random.hpp>
#include <iostream>
#include <string>

#include "CameraInput.hpp"
#include "PBFSolver.hpp"
#include "SimulationInput.hpp"
#include "SimulationManager.hpp"
#include "SimulationParams.hpp"
#include "TestWindows.hpp"
#include "render/BoxContainerRender.hpp"
#include "render/Camera.hpp"
#include "render/ParticleRender.hpp"
#include "render/Shader.hpp"

SimulationParams settings;
constexpr const char* fontPath = "assets/fonts/Google.ttf";

// initialize GLFW and create window
GLFWwindow* createWindow() {
    glfwSetErrorCallback([](int, const char* message) {
        std::cerr << "GLFW: " << message << '\n';
    });

    if (!glfwInit()) {
        return nullptr;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(800, 600, "PBF Viewer", nullptr, nullptr);

    if (!window) {
        return nullptr;
    }

    return window;
}

// create openGL context
bool initializeOpenGL(GLFWwindow* window) {
    glfwMakeContextCurrent(window);
    if (gladLoadGL(glfwGetProcAddress) == 0) {
        std::cerr << "Failed to load OpenGL\n";
        return false;
    }

    glfwSwapInterval(1);
    glClearColor(0.06f, 0.09f, 0.14f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_PROGRAM_POINT_SIZE);
    return true;
}

static std::vector<float> frametimes(120, 0.0f);
static int frametime_offset = 0;

int main() {
    GLFWwindow* window = createWindow();

    if (window == nullptr) {
        return EXIT_FAILURE;
    }

    if (false == initializeOpenGL(window)) {
        return EXIT_FAILURE;
    }

    // create a domaine for all opengl render resource
    {
        // create shader
        const auto shaderDir = std::filesystem::path{ASSET_DIR} / "shader";
        Shader particleShader{shaderDir / "particles.vert", shaderDir / "particles.frag"};
        ParticleRender particleRender;

        // simulation setting
        settings.particleSamplingMode = ParticleSamplingMode::BySpacing;
        settings.kernelRadius = 2.0f * settings.particleSpacing;
        // settings.containerWidthCycleDuration = 1.0f;
        // settings.particleSamplingMode = ParticleSamplingMode::ByCount;
        // settings.particleCount = 20000;

        // initialize simulation scene
        SimulationScene scene{
            Fluids{1000.0f, InitialFluidCube{{0.2f, 1.5f, -0.1f}, {1.35f, 1.25f, 1.35f}}},
            BoxContainer{{0.0f, 0.0f, 0.0f}, {2.0f, 3.0f, 2.0f}}};

        Shader containerShader{shaderDir / "container.vert", shaderDir / "container.frag"};
        BoxContainerRender containerRender;

        // initialize simulation manager
        SimulationManager simulationManager(scene, settings);
        bindSimulationInput(window, simulationManager);
        const auto display = debugDisplay(settings.debugMode, scene.fluids);
        const std::string title = std::string("PBF Viewer | ") + display.label;
        glfwSetWindowTitle(window, title.c_str());

        // upload container to GPU
        containerRender.upload(simulationManager.getContainer());

        // frame the container from an oblique angle
        Camera camera{scene.container.center, -125.0f, -20.0f};
        const float containerRadius = glm::length(scene.container.halfSize);
        camera.move({0.0f, 0.0f, -3.0f * containerRadius});
        MouseState mouse;
        CameraInputSettings cameraInput;
        double lastFrameTime = glfwGetTime();

        // initialize ImGui
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;  // Enable Keyboard Controls
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;   // Enable Gamepad Controls
        ImFont* font = io.Fonts->AddFontFromFileTTF(           // Custom Font
            fontPath,
            16.0f);

        // Setup Platform/Renderer backends
        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init();

        // run loop
        while (!glfwWindowShouldClose(window)) {
            int width = 0;
            int height = 0;
            glfwGetFramebufferSize(window, &width, &height);

            if (width == 0 || height == 0) {
                glfwWaitEvents();
                continue;
            }

            glViewport(0, 0, width, height);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            const float aspectRatio = static_cast<float>(width) / height;

            // calculate frame delta
            const double now = glfwGetTime();
            const float frameDt = static_cast<float>(std::min(now - lastFrameTime, 0.05));  // minimun frame delta = 0.05s
            lastFrameTime = now;

            frametimes[frametime_offset] = ImGui::GetIO().DeltaTime * 1000.0f;
            frametime_offset = (frametime_offset + 1) % frametimes.size();

            // ImGui stuff
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();
            testWindow(simulationManager, scene, settings);
            showStats(frametimes, frametime_offset);

            // update input for camera
            updateCamera(window, camera, mouse, frameDt, cameraInput);

            // update particles and container
            simulationManager.updateSimulation(frameDt);
            const auto* debugValues = simulationManager.getDebugValues(settings.debugMode);
            const bool sampleAvailable = debugValues != nullptr;
            particleRender.upload(simulationManager.getParticles(), debugValues);
            containerRender.upload(simulationManager.getContainer());

            const glm::mat4 viewProjection = camera.projectionMatrix(aspectRatio) * camera.viewMatrix();
            const glm::mat4 viewMatrix = camera.viewMatrix();
            const glm::mat4 projectionMatrix = camera.projectionMatrix(aspectRatio);

            // draw the container and particles using the same camera
            containerShader.use();
            containerShader.setMat4("viewProjection", viewProjection);
            containerRender.draw();

            particleShader.use();
            particleShader.setFloat("minDebugValue", display.minValue);
            particleShader.setFloat("maxDebugValue", display.maxValue);
            particleShader.setBool("hasDebugValues", sampleAvailable);
            particleShader.setBool("divergingColor", display.diverging);
            particleShader.setMat4("projectionMatrix", projectionMatrix);
            particleShader.setMat4("viewMatrix", viewMatrix);
            particleShader.setInt("viewportHeight", height);
            particleShader.setFloat("particleRadius", settings.particleRadius);
            particleRender.draw();

            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }  // deconstruct all opengl render resources

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}