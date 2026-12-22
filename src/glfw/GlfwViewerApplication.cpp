#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <imgui.h>

#include <algorithm>
#include <cstdlib>
#include <glm/geometric.hpp>
#include <glm/gtc/random.hpp>
#include <iostream>
#include <string>
#include <utility>

#include "CameraInput.hpp"
#include "DebugWindows.hpp"
#include "PBFSolver.hpp"
#include "SimulationInput.hpp"
#include "SimulationManager.hpp"
#include "SimulationParams.hpp"
#include "render/Camera.hpp"
#include "render/ColliderRender.hpp"
#include "render/ParticleRender.hpp"
#include "render/Shader.hpp"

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
    glDepthFunc(GL_LESS);
    glEnable(GL_PROGRAM_POINT_SIZE);
    return true;
}

// upload the selected field's color range and update the window title
static void applyDebugDisplay(GLFWwindow* window, const Shader& shader, const DebugDisplay& display) {
    shader.use();
    shader.setFloat("minDebugValue", display.minValue);
    shader.setFloat("maxDebugValue", display.maxValue);
    shader.setVec3("debugColors[0]", display.minColor);
    shader.setVec3("debugColors[1]", display.lowerMidColor);
    shader.setVec3("debugColors[2]", display.midColor);
    shader.setVec3("debugColors[3]", display.upperMidColor);
    shader.setVec3("debugColors[4]", display.maxColor);
    shader.setVec3("missingDebugColor", display.missingColor);
    shader.setVec3("invalidDebugColor", display.invalidColor);
    shader.setBool("magnitudeScale", display.colorScale == DebugColorScale::Magnitude);
    shader.setBool("centeredScale", display.colorScale == DebugColorScale::Centered);
    const std::string title = std::string("PBF Viewer | ") + display.label;
    glfwSetWindowTitle(window, title.c_str());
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
        Shader particleShaderPhong{shaderDir / "particles_sprite.vert", shaderDir / "particles_phong.frag"};
        Shader particleShaderDepth{shaderDir / "particles_sprite.vert", shaderDir / "particles_depth.frag"};
        Shader particleShaderThickness{shaderDir / "particles_sprite.vert", shaderDir / "particles_thickness.frag"};
        Shader particleShaderSmooth{shaderDir / "particles_quad.vert", shaderDir / "particles_smooth.frag"};
        Shader particleShaderNoise{shaderDir / "particles_sprite.vert", shaderDir / "particles_noise.frag"};
        Shader particleShaderComposition{shaderDir / "particles_quad.vert", shaderDir / "particles_composition.frag"};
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
        PlaneCollider plane = {planeTransform, glm::vec3{10.0f, 10.0f, 0.5f}};
        scene.getColliders().planes.emplace_back(plane);
        Shader containerShader{shaderDir / "container.vert", shaderDir / "container.frag"};
        ColliderRender colliderRender;

        SimulationManager simulationManager(std::move(scene), settings);
        InputContext inputContext{simulationManager,
                                  {&containerShader,
                                   &particleShaderPhong,
                                   &particleShaderDepth,
                                   &particleShaderThickness,
                                   &particleShaderSmooth,
                                   &particleShaderNoise,
                                   &particleShaderComposition}};
        bindSimulationInput(window, inputContext);
        SimulationPanelState panel{simulationManager.getParams(), {}};

        DebugMode displayedMode = simulationManager.getParams().debugMode;
        auto display = simulationManager.getDebugDisplay(displayedMode);
        applyDebugDisplay(window, particleShaderPhong, display);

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
        const auto fontPath = shaderDir.parent_path() / "fonts" / "Google.ttf";
        const auto fontFilename = fontPath.string();
        io.Fonts->AddFontFromFileTTF(reinterpret_cast<const char*>(fontFilename.c_str()), 16.0f);

        // Setup Platform/Renderer backends
        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init();

        // run loop
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
            int width = 0;
            int height = 0;
            glfwGetFramebufferSize(window, &width, &height);

            if (width == 0 || height == 0) {
                glfwWaitEvents();
                lastFrameTime = glfwGetTime();
                continue;
            }

            glViewport(0, 0, width, height);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            const float aspectRatio = static_cast<float>(width) / height;

            // calculate frame delta
            const double now = glfwGetTime();
            const float frameDt = static_cast<float>(std::min(now - lastFrameTime, 0.05));  // limit elapsed time after a slow frame
            lastFrameTime = now;

            // build the control panel before advancing the simulation
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();
            testWindow(simulationManager, panel);
            frametimes[frametime_offset] = io.DeltaTime * 1000.0f;
            frametime_offset = (frametime_offset + 1) % frametimes.size();
            showStats(frametimes, frametime_offset);

            // update input for camera
            updateCamera(window, camera, mouse, frameDt, cameraInput, !io.WantCaptureMouse, !io.WantCaptureKeyboard);

            // update particles and container
            simulationManager.updateSimulation(frameDt);
            const auto activeParams = simulationManager.getParams();
            const auto selectedDisplay = simulationManager.getDebugDisplay(activeParams.debugMode);
            if (activeParams.debugMode != displayedMode ||
                selectedDisplay.minValue != display.minValue || selectedDisplay.maxValue != display.maxValue) {
                displayedMode = activeParams.debugMode;
                display = selectedDisplay;
                applyDebugDisplay(window, particleShaderPhong, display);
            }
            const auto* debugValues = simulationManager.getDebugValues(displayedMode);
            const bool sampleAvailable = debugValues != nullptr;
            particleRender.upload(simulationManager.getParticles(), debugValues);

            const glm::mat4 viewProjection = camera.projectionMatrix(aspectRatio) * camera.viewMatrix();
            const glm::mat4 viewMatrix = camera.viewMatrix();
            const glm::mat4 projectionMatrix = camera.projectionMatrix(aspectRatio);

            // draw the container and particles using the same camera
            containerShader.use();
            containerShader.setMat4("viewProjection", viewProjection);
            colliderRender.draw(simulationManager.getColliders());

            const glm::vec2 range = particleRender.depthRange(viewMatrix);
            auto applySpriteUniforms = [&](Shader& shader) {
                applyDebugDisplay(window, shader, display);
                shader.use();
                shader.setBool("hasDebugValues", sampleAvailable);
                shader.setMat4("projectionMatrix", projectionMatrix);
                shader.setMat4("viewMatrix", viewMatrix);
                shader.setInt("viewportHeight", height);
                shader.setFloat("particleRadius", activeParams.particleRadius);
                shader.setFloat("uNear", camera.nearPlane());
                shader.setFloat("uFar", camera.farPlane());
                shader.setFloat("uDisplayMax", range.y);
            };

            switch (activeParams.renderType) {
                case RenderType::BlinnPhong:
                    applySpriteUniforms(particleShaderPhong);
                    particleRender.draw();
                    break;
                case RenderType::Depth:
                    applySpriteUniforms(particleShaderDepth);
                    particleRender.draw();
                    break;
                case RenderType::Thickness:
                    glEnable(GL_DEPTH_TEST);
                    glDepthMask(GL_FALSE);
                    glEnable(GL_BLEND);
                    glBlendFunc(GL_ONE, GL_ONE);
                    applySpriteUniforms(particleShaderThickness);
                    particleRender.draw();
                    glDepthMask(GL_TRUE);
                    glDisable(GL_BLEND);
                    break;
                case RenderType::Smooth:
                    applySpriteUniforms(particleShaderSmooth);
                    particleRender.draw();
                    break;
                case RenderType::Noise:
                    applySpriteUniforms(particleShaderNoise);
                    particleRender.draw();
                    break;
                case RenderType::Composition:
                    applySpriteUniforms(particleShaderComposition);
                    particleRender.draw();
                    break;
                default:
                    applySpriteUniforms(particleShaderPhong);
                    particleRender.draw();
                    break;
            }

            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            glfwSwapBuffers(window);
        }

        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }  // deconstruct all opengl render resources

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}