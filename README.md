# AtomSimulation

A real-time 3D atomic orbital visualization built from scratch using **C++ and Vulkan 1.4**.

AtomSimulation explores the visualization of quantum-mechanical electron orbitals through GPU-based volumetric raymarching. Instead of representing electrons as tiny particles following fixed circular paths, the project focuses on rendering the spatial probability distributions described by quantum mechanics.

The goal is to build an interactive, real-time visualization while exploring modern graphics programming, GPU rendering pipelines, and low-level Vulkan development.

## Overview

In quantum mechanics, an electron is described by a wavefunction rather than a definite classical trajectory. The squared magnitude of this wavefunction, |ψ|², represents the probability density of finding an electron at a particular position in space.

AtomSimulation visualizes this probability density as a three-dimensional electron cloud.

The raymarching system supports different atomic orbitals, including:

- **1s orbital:** A spherically symmetric probability distribution.
- **2p orbital:** A two-lobed probability distribution with a nodal plane.

Dear ImGui provides an interactive interface for switching between orbitals and adjusting visualization parameters at runtime.

## Controls

The **Atom Simulation** ImGui panel provides runtime controls for orbital selection and appearance, including orbital radius, density, and cloud tint.

The camera can also be used to explore the visualization in 3D.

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

The project uses GPU-based volumetric raymarching rather than traditional mesh geometry to represent electron clouds.

A fullscreen triangle is rendered, and the fragment shader reconstructs camera rays using camera matrices. These rays are then marched through a three-dimensional density field, where the orbital probability distribution is evaluated.

The rendering pipeline consists of:

1. **Ray Generation:** A fullscreen triangle is rendered, and camera information is used to reconstruct view rays.
2. **Raymarching:** Rays are stepped through the orbital's three-dimensional density field.
3. **Density Evaluation:** The fragment shader evaluates the orbital probability density at sampled positions.
4. **HDR Rendering:** The resulting image is rendered to a floating-point HDR color attachment using `VK_FORMAT_R16G16B16A16_SFLOAT`.
5. **Post-processing:** Separate fullscreen rendering passes process the HDR output before presenting the final image to the swapchain.

This modular approach separates orbital rendering from post-processing, making it easier to introduce effects such as bloom and tone mapping.

## Technology Stack

| Technology | Purpose |
|---|---|
| C++26 | Application and rendering logic |
| Vulkan 1.4 | Low-level graphics and GPU resource management |
| GLSL 460 | GPU shader programming |
| SDL3 | Window creation and input handling |
| Dear ImGui | Interactive runtime controls |
| GLM | Vector and matrix mathematics |
| Volk | Vulkan function loading |
| Vulkan Memory Allocator (VMA) | GPU memory allocation |
| shaderc | Runtime shader compilation |
| CMake | Build system |
| vcpkg | Dependency management |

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
├── vcpkg.json
└── README.md
```

The project structure may evolve as development continues.

## Current Development

The primary focus is building a configurable orbital raymarcher and a modular HDR rendering pipeline.

Implemented components include:

- Vulkan instance, physical device, and logical device initialization.
- SDL3 window and Vulkan surface integration.
- Vulkan dynamic rendering.
- Dear ImGui integration with Vulkan and SDL3.
- Interactive ImGui interface for orbital selection and visualization parameters.
- Camera movement, orientation, and matrix-based ray reconstruction.
- GPU-based volumetric raymarching.
- 1s and 2p orbital density evaluation.
- HDR rendering targets using `VK_FORMAT_R16G16B16A16_SFLOAT`.
- Per-frame rendering resources.
- Synchronization using Vulkan synchronization2 and timeline semaphores.
- Fullscreen compositing pipeline and descriptor sets.
- Separate render targets for post-processing.

## Planned Features

- **Additional Orbitals:** Extend support to 3p, 3d, and other orbital configurations.
- **Bloom:** Implement bright-pass extraction and separable Gaussian blur.
- **Tone Mapping:** Improve HDR output and final color reproduction.
- **Quantum State Controls:** Experiment with orbital quantum numbers and different probability distributions.
- **Visualization Controls:** Expand interactive controls for orbital parameters and cloud appearance.
- **Visual Improvements:** Improve the appearance, clarity, and representation of probability distributions.

## Project Goals

Beyond creating an atomic visualization, this project is an opportunity to explore:

- Modern Vulkan graphics programming.
- Explicit GPU memory management and synchronization.
- Volumetric raymarching and rendering.
- Shader-based mathematical models.
- HDR rendering and post-processing.
- The relationship between mathematical models and their visual representations.

The long-term goal is to create an interactive atomic visualization where different quantum states and orbital configurations can be explored in real time.

---

**Status:** Work in progress.

Built as an exploration of quantum mechanics, real-time rendering, and modern graphics programming.