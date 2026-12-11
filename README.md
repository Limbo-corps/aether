<!--
  Aether — an experimental 3D game engine built with C++20 and Vulkan.
-->
<h1 align="center">Aether</h1>

<p align="center">
  <strong>An experimental 3D game engine built from the ground up with C++ and Vulkan.</strong>
</p>

<p align="center">
  <img src="assets/mascot.png" alt="Aether mascot" width="220">
</p>

<p align="center">
  <a href="https://github.com/prasangeet/aether"><img src="https://img.shields.io/badge/language-C%2B%2B20-blue.svg" alt="C++20"></a>
  <a href="https://www.vulkan.org/"><img src="https://img.shields.io/badge/graphics-Vulkan-red.svg" alt="Vulkan"></a>
  <a href="https://www.libsdl.org/"><img src="https://img.shields.io/badge/windowing-SDL3-6b4fbb.svg" alt="SDL3"></a>
  <a href="https://cmake.org/"><img src="https://img.shields.io/badge/build-CMake-064f8c.svg" alt="CMake"></a>
  <img src="https://img.shields.io/badge/status-early%20development-orange.svg" alt="Early development">
</p>

---

## Documentation

Start at the [Aether Engine documentation portal](docs/index.html). The [current technical reference](docs/reference.html) describes the repository implementation, while the [complete step-by-step engine and Vulkan tutorial](docs/tutorial/index.html) preserves the Notion learning guide across individual chapter pages.

## About

**Aether** is an experimental 3D game engine project written in modern C++. It is being developed from first principles, with Vulkan providing low-level graphics access and SDL3 handling the window and platform layer.

The goal is to understand and build the foundations of a real-time 3D engine: rendering, resource management, scene representation, and eventually the tools and workflows needed to create interactive 3D applications.

Aether is currently in its early development stage. The project is focused on establishing a clean, maintainable engine foundation before expanding into higher-level systems.

## Current features

The current implementation includes:

- **Vulkan initialization** — instance creation, physical-device selection, queue-family discovery, logical-device and surface setup.
- **Swapchain management** — swapchain creation, image views, presentation, and recreation after framebuffer resizing.
- **Dynamic rendering** — rendering through Vulkan's dynamic-rendering commands.
- **Graphics pipeline** — shader modules, pipeline layout, vertex input, and graphics pipeline setup.
- **GPU buffers** — reusable Vulkan buffer abstraction with CPU-visible memory uploads.
- **Indexed drawing** — vertex and index buffers used to draw a quad.
- **Depth testing** — depth attachment creation, layout transitions, and depth-based fragment testing.
- **Uniform buffers** — model, view, and projection matrices supplied to the vertex shader.
- **Camera navigation** — frame-rate-independent WASD movement, vertical movement, and RMB mouse-look.
- **Window and input layer** — SDL3 window lifecycle, event polling, keyboard state, and mouse input.
- **Frame timing** — a small time utility that measures frame delta time.

## Technology stack

| Technology | Role |
| --- | --- |
| C++20 | Engine implementation |
| Vulkan | Low-level graphics API |
| SDL3 | Window creation and input |
| GLM | Mathematics and transformation matrices |
| CMake | Build configuration |
| Ninja (recommended) | Build backend |

## Getting started

### Requirements

Aether currently expects the following development dependencies:

- A C++20-compatible compiler (GCC or Clang).
- CMake 3.25 or newer.
- Ninja (recommended).
- Vulkan development headers and loader, plus a working Vulkan driver.
- SDL3 development package with its CMake package configuration.
- GLM development package with its CMake package configuration.
- Vulkan validation layers if validation is enabled.

Package names and installation commands vary by operating system and distribution. Make sure CMake can locate the Vulkan, SDL3, and GLM packages before configuring the project.

### Clone

```bash
git clone https://github.com/prasangeet/aether.git
cd aether
```

### Configure

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
```

To disable the sandbox executable:

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DAETHER_BUILD_SANDBOX=OFF
```

Vulkan validation is enabled by default. To disable it:

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DAETHER_ENABLE_VALIDATION=OFF
```

### Build

```bash
cmake --build build
```

### Run the sandbox

Run the executable from the repository root:

```bash
./build/sandbox/AetherSandbox
```

The working directory matters: the sandbox currently loads its compiled shader files using paths under `assets/shaders/`.

## Controls

The current sandbox camera supports:

| Input | Action |
| --- | --- |
| Hold **W** | Move forward |
| Hold **S** | Move backward |
| Hold **A** | Strafe left |
| Hold **D** | Strafe right |
| Hold **E** | Move up |
| Hold **Q** | Move down |
| Hold **Right Mouse Button** and move the mouse | Look around |

Camera movement is scaled by frame delta time, so its speed is not directly tied to the frame rate.

## Repository layout

```text
aether/
├── assets/
│   ├── logo.png
│   ├── mascot.png
│   └── shaders/             # GLSL sources and compiled SPIR-V
├── engine/
│   ├── include/Aether/
│   │   ├── Core/            # Application, input, and time
│   │   ├── Math/            # Math utilities and transforms
│   │   ├── Platform/        # SDL3 window abstraction
│   │   ├── Renderer/        # Renderer data structures and Vulkan layer
│   │   └── Scene/           # Camera and camera controller
│   ├── src/
│   │   ├── Core/
│   │   ├── Platform/
│   │   ├── Renderer/Vulkan/
│   │   └── Scene/
│   └── CMakeLists.txt
├── sandbox/
│   ├── src/main.cpp         # Sandbox entry point
│   └── CMakeLists.txt
├── CMakeLists.txt
└── README.md
```

The engine is built as a static library named `AetherEngine`. The sandbox is a separate executable that links against it.

## Development direction

The project is being developed incrementally. Areas of future work include:

- Separating renderer-facing APIs from Vulkan-specific implementation details.
- Mesh and model loading.
- Texture and material systems.
- Scene and entity management.
- Lighting and shadowing.
- An editor and visual scene workflow.
- Physics, animation, and scripting.

These are goals, not features currently available in the repository. The immediate priority is a reliable rendering foundation and a maintainable engine architecture.

## Contributing

Aether is an evolving learning and engineering project. Bug reports, focused discussions, and contributions are welcome.

Before opening a pull request:

1. Keep changes focused and consistent with the existing C++ style.
2. Build the project with CMake.
3. Test changes in the sandbox where applicable.
4. Include relevant details in the pull request description.

For substantial architectural changes, opening an issue or discussion first is recommended.

---

<p align="center">
  <sub>Built with C++, Vulkan, and curiosity.</sub>
</p>
