# Position Based Fluids

A course project to reproduce the Position Based Fluids (PBF) method.

## Requirements

- CMake 3.22 or later, Git, and a C/C++ toolchain with C++23 support.
- Internet access on the first CMake configure. CMake downloads GLM and tinyobjloader, plus GLFW and Dear ImGui when building the viewer. The GLAD sources are included in `third_party/glad`.
- A desktop graphics environment with OpenGL 3.3 Core support to run the viewer.

## Build and run from a terminal

Run these commands from the project root

```bash
./prepare.sh    # [debug|release]
./compile.sh    # builds selected profile
./run.sh        # runs the compiled target
```

The viewer target is `pbf_glfw_viewer`. OpenMP is optional. Configure a separate build with
`cmake -S . -B build/openmp -DPBF_ENABLE_OPENMP=ON` to enable it. On macOS with Apple Clang and
Homebrew libomp, also pass `-DOpenMP_ROOT="$(brew --prefix libomp)"`.

## Run in VS Code

1. Open the project root in VS Code and install Microsoft's **C/C++** and **CMake Tools** extensions.
2. Open the command palette (`⌘⇧P` on macOS or `Ctrl+Shift+P` on Windows and Linux). Run `CMake: Select a Kit` and choose your installed toolchain. Run `CMake: Configure`, then `CMake: Build`.
3. Run `CMake: Set Launch/Debug Target` and select `pbf_glfw_viewer`. Run `CMake: Run Without Debugging` or use the play button next to **Launch** in the CMake Tools sidebar.

## Viewer controls

| Input                                | Action                  |
| ------------------------------------ | ----------------------- |
| Hold the right mouse button and drag | Look around             |
| `W` / `S`                            | Move forward / backward |
| `A` / `D`                            | Move left / right       |
| `Q` / `E`                            | Move down / up          |
