# AtomSimulation

A real-time 3D atomic orbital visualization built from scratch using **C++ and Vulkan**.

AtomSimulation explores the visualization of quantum-mechanical electron orbitals through GPU-based raymarching. Rather than representing electrons as tiny particles following fixed circular paths, the project focuses on rendering the spatial probability distributions described by quantum mechanics.

The goal is to build a real-time, interactive visualization while exploring modern graphics programming concepts, GPU rendering pipelines, and Vulkan.

## Overview

In quantum mechanics, an electron is described by a wavefunction rather than a definite classical trajectory. The square of the wavefunction's magnitude represents the probability density of finding an electron at a particular position.

This project visualizes that probability density as a three-dimensional electron cloud.

The raymarcher supports both the spherical **1s atomic orbital** and the two-lobed **2p atomic orbital**. Dear ImGui provides runtime controls for switching between them and tuning their appearance.

## Controls

Use the ImGui **Atom Simulation** panel to change the orbital type, orbital radius, density, and cloud tint. The scene can also be explored using the camera controls:

| Input | Action |
|---|---|
| W | Move forward |
| A | Move left |
| S | Move backward |
| D | Move right |
| Mouse | Look around |
| Tab | Toggle mouse capture |
| Escape | Release mouse capture |

## Rendering Approach

The project uses a GPU-based raymarching approach.

Instead of generating a traditional mesh for the electron cloud, the fragment shader evaluates the orbital's density function throughout 3D space.

The rendering process consists of:

1. **Ray Generation:** A fullscreen triangle is rendered, and camera information is used to reconstruct rays through the scene.
2. **Raymarching:** Rays are stepped through the orbital's 3D density field.
3. **Density Evaluation:** The shader evaluates the probability density at sampled positions.
4. **HDR Rendering:** The resulting image is rendered into an HDR color attachment using `VK_FORMAT_R16G16B16A16_SFLOAT`.
5. **Compositing:** A separate fullscreen pass samples the HDR image and outputs it to the swapchain.

This separation allows additional post-processing effects to be introduced without changing the orbital raymarching pass.

## Technology Stack

| Technology | Purpose |
|---|---|
| C++ | Core application and rendering logic |
| Vulkan 1.4 | Low-level graphics and GPU resource management |
| GLSL 460 | GPU shaders |
| SDL3 | Window creation and input handling |
| Dear ImGui | Runtime orbital controls |
| GLM | Vector and matrix mathematics |
| Volk | Vulkan function loading |
| Vulkan Memory Allocator (VMA) | GPU memory allocation |
| shaderc | Runtime shader compilation |
| CMake | Build system |

## Project Structure

```text
AtomSimulation/
├── src/
│   ├── application.h
│   ├── application.cpp
│   ├── camera.h
│   ├── camera.cpp
│   └── ...
├── shaders/
│   ├── shader.vert
│   ├── shader.frag
│   ├── composite.vert
│   └── composite.frag
├── CMakeLists.txt
└── README.md
```

The exact structure may evolve as the project develops.

## Current Development

The current development focus is the configurable orbital raymarcher and its HDR rendering pipeline.

Implemented or developed components include:

- Vulkan instance, physical device, and logical device initialization.
- SDL3 window and surface integration with Dear ImGui controls.
- Vulkan dynamic rendering and ImGui overlay rendering.
- Camera matrices and ray reconstruction.
- GPU-based 1s and 2p orbital raymarching.
- Runtime orbital radius, density, and tint customization.
- HDR image targets using floating-point color formats.
- Per-frame resources and timeline semaphore synchronization.
- Composite rendering pipeline and descriptor sets.

## Planned Features

- **Additional Orbitals:** Support for 3p, 3d, and other atomic orbitals.
- **Bloom:** Improve bright-pass extraction and separable Gaussian blur.
- **Tone Mapping:** Improve HDR output and color reproduction.
- **Quantum State Controls:** Experiment with orbital quantum numbers and different probability distributions.
- **Visual Improvements:** Improve the appearance, clarity, and representation of orbital probability clouds.

## Project Goals

Beyond creating an atomic visualization, this project is an opportunity to explore:

- Modern Vulkan graphics programming.
- Explicit GPU memory and synchronization management.
- Raymarching and volumetric rendering.
- Shader-based mathematical models.
- HDR rendering and post-processing.
- The relationship between mathematical models and their visual representations.

The long-term goal is to create an interactive atomic visualization where different quantum states and orbital configurations can be explored in real time.

---

**Status:** Work in progress.

More features and rendering improvements are being developed.