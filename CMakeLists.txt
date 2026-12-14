cmake_minimum_required(VERSION 3.22.0)
project(Projet3D_PBF LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# GLM library
set(GLM_BUILD_LIBRARY OFF)
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 0af55ccecd98d4e5a8d1fad7de25ba429d60e863  # GLM 1.0.1
)
FetchContent_MakeAvailable(glm)

#Tiny obj loader
FetchContent_Declare(
    tinyobjloader
    GIT_REPOSITORY https://github.com/tinyobjloader/tinyobjloader.git
    GIT_TAG v2.0.0rc13
)
FetchContent_MakeAvailable(tinyobjloader)

# PBF static core library
add_library(pbf_core STATIC
    src/core/Colliders.cpp
    src/core/GeometryVolume.cpp
    src/core/NeighborSearchEngine.cpp
    src/core/PBFSolver.cpp
    src/core/SimulationManager.cpp
    src/core/SimulationScene.cpp
    src/core/TriangleMesh.cpp
    src/core/SimulationDebug.cpp
    src/core/kernelFunctions.cpp
)
target_include_directories(pbf_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core"
)
target_link_libraries(pbf_core PUBLIC glm::glm PRIVATE tinyobjloader)

# enable the experimental cpu parallel path
option(PBF_ENABLE_OPENMP "Allow OpenMP" ON)
if(PBF_ENABLE_OPENMP)
    find_package(OpenMP REQUIRED COMPONENTS CXX)
    target_link_libraries(pbf_core PUBLIC OpenMP::OpenMP_CXX)
endif()


# ancien projet, pas toucher
# project executable target
# add_executable(Projet3D_PBF src/main.cpp)
# target_link_libraries(Projet3D_PBF PRIVATE pbf_core)

# ImGui library
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.93.1
)

FetchContent_MakeAvailable(imgui)

find_package(OpenGL REQUIRED)

# Create an imgui directory in the build folder
file(CREATE_LINK
    ${imgui_SOURCE_DIR}
    ${CMAKE_BINARY_DIR}/imgui
    SYMBOLIC
)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp

    # TODO: Enlever
    ${imgui_SOURCE_DIR}/imgui_demo.cpp

    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(imgui PUBLIC
    ${CMAKE_BINARY_DIR}
    ${imgui_SOURCE_DIR}
)

target_link_libraries(imgui PUBLIC
    glfw
    OpenGL::GL
)

# GLFW app target
option(PBF_BUILD_GLFW "Build the GLFW particle viewer" ON)
if(PBF_BUILD_GLFW)
    set(GLFW_BUILD_DOCS OFF)
    set(GLFW_BUILD_TESTS OFF)
    set(GLFW_BUILD_EXAMPLES OFF)

    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4
    )
    FetchContent_MakeAvailable(glfw)

    # glad library target
    add_library(pbf_glad STATIC third_party/glad/src/gl.c)
    target_include_directories(pbf_glad PUBLIC third_party/glad/include)

    add_executable(pbf_glfw_viewer
        src/glfw/GlfwViewerApplication.cpp
        src/glfw/CameraInput.cpp
        src/glfw/SimulationInput.cpp

        src/render/BoxContainerRender.cpp
        src/render/ColliderRender.cpp
        src/render/Camera.cpp
        src/render/Shader.cpp
        src/render/ParticleRender.cpp
    )

    target_include_directories(pbf_glfw_viewer PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    target_compile_definitions(pbf_glfw_viewer PRIVATE
        ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
    )
    target_link_libraries(pbf_glfw_viewer PRIVATE pbf_core glfw pbf_glad imgui)
endif()


