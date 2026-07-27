# N-Body Gravity Simulation (CUDA + OpenGL)

A real-time, GPU-accelerated N-body gravitational simulation, built from scratch in C++/CUDA/OpenGL. Hundreds of particles interact under mutual gravity, computed entirely on the GPU and rendered live with an interactive 3D camera — no CPU involvement in the physics loop after startup.

# Demo Video



https://github.com/user-attachments/assets/b4ee4a0b-6abe-4dcc-8f22-d146ae2e32a4



## Features

- **Real N-body gravitational physics** — every particle attracts every other particle via Newtonian gravity, computed each frame on the GPU
- **CUDA–OpenGL interop (zero-copy)** — CUDA writes particle positions directly into the OpenGL vertex buffer; there is no CPU round-trip in the render loop
- **Shared memory tiling** — the force-computation kernel uses block-level shared memory to reduce redundant global memory reads, a standard GPU optimization technique for O(n²) N-body problems
- **Interactive 3D camera** — left-drag to orbit, right-drag to pan, scroll to zoom
- **Soft, glowing particle rendering** — custom fragment shader with radial falloff and additive blending

## Tech Stack

| Component | Purpose |
|---|---|
| CUDA (13.x) | GPU physics kernels, CUDA–OpenGL interop |
| OpenGL 4.3 (core profile) | Rendering |
| GLFW | Window/context creation, input |
| GLAD | OpenGL function loading |
| GLM | Camera/view/projection matrix math |
| Thrust | GPU buffer management (device_vector) |
| CMake + vcpkg | Build system and dependency management |

## Architecture

```mermaid
flowchart TD
    A[Main Loop - CPU] --> B[Map VBO for CUDA access]
    B --> C[computeForcesKernel<br/>reads positions via shared-memory tiles<br/>writes velocity]
    C --> D[updatePositionsKernel<br/>reads velocity, writes position]
    D --> E[Unmap VBO]
    E --> F[OpenGL draws directly<br/>from VBO memory]
    F --> A

    style C fill:#2d3748,stroke:#63b3ed,color:#fff
    style D fill:#2d3748,stroke:#63b3ed,color:#fff
    style F fill:#2d3748,stroke:#f6ad55,color:#fff
```

**Why two kernels, not one:** `computeForcesKernel` and `updatePositionsKernel` are deliberately separate launches rather than one combined kernel. A single kernel would let some threads write their updated position while other threads are still reading (now-stale) positions for their own force calculation — a read-after-write race condition. Splitting into two kernels relies on CUDA's guarantee that launches on the same stream execute in order, eliminating the race with no extra synchronization primitives needed.

**Why zero-copy interop matters:** the VBO is mapped directly into CUDA's address space each frame (`cudaGraphicsMapResources` / `cudaGraphicsResourceGetMappedPointer`), so the kernels write straight into the memory OpenGL will render from. Position data never leaves the GPU.

## Building (Windows)

Requires the CUDA Toolkit, a recent Visual Studio with C++ workload, and vcpkg (bundled with recent VS installs).

```bash
cmake -B build -DCMAKE_TOOLCHAIN_FILE="<path-to-vcpkg>/scripts/buildsystems/vcpkg.cmake"
cmake --build build
build\Debug\nbody_sim.exe
```

vcpkg will automatically fetch and build GLFW, GLAD, and GLM on first configure.

## Controls

| Input | Action |
|---|---|
| Left-click + drag | Orbit camera |
| Right-click + drag | Pan camera |
| Scroll | Zoom in/out |

## Notes on the physics

- Gravity uses a **softening factor** added to the squared distance term, preventing force singularities when particles pass very close to each other — standard practice in N-body simulations, trading a small amount of physical accuracy near-contact for numerical stability.
- **The gravitational constant `G` is not physically accurate — it's tuned for visual effect.** The real-world value (~6.674 × 10⁻¹¹) is far too small to produce visible motion at the simulation's scale (particles roughly within a `-1` to `1` unit range). `G` is instead set to a much larger value so gravitational attraction is clearly visible within a reasonable timeframe. This is standard practice in real-time gravity demos — no interactive N-body visualization uses the real constant.
