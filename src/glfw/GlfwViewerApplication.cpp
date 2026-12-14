#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <imgui/imgui.h>

#include <cstdlib>
#include <iostream>
#include <string>
#include <glm/geometric.hpp>
#include <glm/gtc/random.hpp>
#include <utility>

#include "PBFSolver.hpp"
#include "render/ColliderRender.hpp"
#include "render/Camera.hpp"
#include "render/Shader.hpp"
#include "render/ParticleRender.hpp"
#include "CameraInput.hpp"
#include "SimulationManager.hpp"
#include "SimulationInput.hpp"
#include "SimulationParams.hpp"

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
        SimulationParams settings;
        settings.particleSamplingMode = ParticleSamplingMode::BySpacing;
        settings.kernelRadius = 2.0f * settings.particleSpacing;
        settings.containerWidthCycleDuration = 2.0f;
        // give the density constraint time to respond as the tank contracts
        // settings.particleSamplingMode = ParticleSamplingMode::ByCount;
        // settings.particleCount = 20000;

        // initialize simulation scene
        SimulationScene scene;
        scene.addSphereFluid(SphereVolume{{-0.15f, 10.0f, -0.1f}, 1.2f});
        // place the initial pool between the inner bottom and y = -1
        scene.addBoxFluid(BoxVolume{{0.0f, 1.0f, 0.0f}, {2.0f, 2.0f, 2.0f}});

        // load the tank as a solid mesh with an open cavity
        const Transform tankTranform;
        auto tankVolume = loadMeshVolume(shaderDir.parent_path() / "models" / "open_tank.obj");
        const Aabb tankBounds = tankVolume.getBounds();
        scene.getColliders().meshColliders.emplace_back(tankTranform, std::move(tankVolume));

        // add a cube as an obstacle
        Transform obstacleTransform;
        obstacleTransform.position = {0.0f, 5.5f, 0.0f};
        obstacleTransform.scale = glm::vec3{2.5f, 1.0f, 2.5f};
        obstacleTransform.rotation = glm::angleAxis(glm::radians(25.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        scene.getColliders().meshColliders.emplace_back(obstacleTransform, loadMeshVolume(shaderDir.parent_path() / "models" / "cube_obstacle.obj"));

        // add a platform under tank
        Transform planeTransform;
        planeTransform.position = {0.0f, -5.0f, 0.0f};
        PlaneCollider plane = {planeTransform, glm::vec3{10.0f, 10.0f,0.5f}};
        scene.getColliders().planes.emplace_back(plane);
        Shader containerShader{shaderDir / "container.vert", shaderDir / "container.frag"};
        ColliderRender colliderRender;

        Aabb fluidBounds;
        scene.initialFluidBounds(fluidBounds);
        const auto display = debugDisplay(settings.debugMode, scene.getRestDensity(), fluidBounds.max.y - fluidBounds.min.y);

        // upload the color scale for the selected debug mode
        particleShader.use();
        particleShader.setFloat("minDebugValue", display.minValue);
        particleShader.setFloat("maxDebugValue", display.maxValue);
        particleShader.setVec3("debugColors[0]", display.minColor);
        particleShader.setVec3("debugColors[1]", display.lowerMidColor);
        particleShader.setVec3("debugColors[2]", display.midColor);
        particleShader.setVec3("debugColors[3]", display.upperMidColor);
        particleShader.setVec3("debugColors[4]", display.maxColor);
        particleShader.setVec3("missingDebugColor", display.missingColor);
        particleShader.setVec3("invalidDebugColor", display.invalidColor);
        particleShader.setBool("magnitudeScale", display.colorScale == DebugColorScale::Magnitude);
        particleShader.setBool("centeredScale", display.colorScale == DebugColorScale::Centered);

        SimulationManager simulationManager(std::move(scene), settings);
        bindSimulationInput(window, simulationManager);
        const std::string title = std::string("PBF Viewer | ") + display.label;
        glfwSetWindowTitle(window, title.c_str());

        // frame the box from an oblique angle.
        Camera camera{tankTranform.toWorldPoint((tankBounds.min + tankBounds.max) * 0.5f), -125.0f, -20.0f};
        const float containerRadius = glm::length(tankBounds.max - tankBounds.min) * 0.5f;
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

            const glm::mat4 viewProjection = camera.projectionMatrix(aspectRatio) * camera.viewMatrix();
            const glm::mat4 viewMatrix = camera.viewMatrix();
            const glm::mat4 projectionMatrix = camera.projectionMatrix(aspectRatio);

            // draw the container and particles using the same camera
            containerShader.use();
            containerShader.setMat4("viewProjection", viewProjection);
            colliderRender.draw(simulationManager.getColliders());

            particleShader.use();
            particleShader.setBool("hasDebugValues", sampleAvailable);
            particleShader.setMat4("viewProjection", viewProjection);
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