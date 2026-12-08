# Solar System — Computer Graphics Project Report

**Course:** Computer Graphics  
**Stack:** C++17 · OpenGL 3.3 Core · GLFW 3.4 · GLAD · GLM 1.0.1 · `stb_image` · CMake / CTest

---

## 1. Project Overview

This application is a real-time, interactive 3D simulation of the Solar System built from scratch in C++17 and shader-based OpenGL 3.3 Core. It renders the Sun, all eight planets, and eight major moons in a hierarchical parent-child transform system, surrounded by a 2,200-asteroid instanced belt, orbital path rings, Saturn's translucent rings, Earth's day/night/cloud layers, a Milky Way cubemap skybox, and an interactive 2D HUD rendered solely with OpenGL quads and a bitmap font atlas.

---

## 2. System Architecture

```text
solar-system/
├─ CMakeLists.txt
├─ external/
│  ├─ glad/             # OpenGL 3.3 Core + KHR_debug + EXT_texture_filter_anisotropic
│  └─ stb/              # stb_image.h
├─ assets/
│  ├─ fonts/            # 16x16 monospace bitmap font atlas (512x512 RGBA)
│  ├─ shaders/          # GLSL 330 core vertex & fragment shaders
│  └─ textures/         # 2K equirectangular planet maps, rings, clouds, Milky Way
├─ src/
│  ├─ main.cpp          # Application loop, input dispatch, focus & HUD actions
│  ├─ core/             # Window, Shader, Mesh, Texture, Framebuffer (reserved)
│  ├─ scene/            # Camera, Planet, SolarSystem, Skybox, Rings, AsteroidBelt
│  ├─ render/           # Renderer, TextRenderer, Hud
│  └─ util/             # Config, SimClock, SphereGenerator
├─ tests/
│  └─ test_main.cpp     # Headless CTest unit tests
└─ docs/
   ├─ credits.md        # Texture sources and CC BY 4.0 attributions
   ├─ report.md         # Architecture, pipeline, and technique-to-topic mapping
   └─ defense_prep.md   # Team walkthrough and oral defense Q&A guide
```

### Core Responsibilities

| Module | Ownership / Responsibility |
| --- | --- |
| `Window` | GLFW window lifecycle, OpenGL 3.3 Core context, `KHR_debug` callback, HiDPI-scaled cursor & input polling |
| `Shader` | Compiles/links GLSL `.vert`/`.frag` stages, logs diagnostics with file paths, uploads uniforms |
| `Mesh` | Owns VAO, VBO, EBO with fixed vertex layout (`0` pos, `1` normal, `2` uv, `3` tangent) and `drawInstanced` |
| `Texture` | Loads images via `stb_image` as sRGB or linear, generates mipmaps, applies guarded anisotropic filtering |
| `SphereGenerator` | Generates indexed unit UV spheres with outward normals, seam-duplicated UVs, and analytical tangents |
| `Planet` / `SolarSystem` | Stores `PlanetData` for 17 bodies and computes isolated parent-child world transforms |
| `Camera` | Dual-mode right-handed camera (`Orbit` with focus tracking and `Fly` with bounded range & FOV zoom) |
| `Skybox` | Converts equirectangular Milky Way texture to a 6-face `GL_TEXTURE_CUBE_MAP` with procedural fallback |
| `Rings` | Translucent 128-segment annulus mesh mapped radially to Saturn's ring alpha texture |
| `AsteroidBelt` | 2,200 deterministically seeded rocky meshes rendered via a single instanced draw call |
| `TextRenderer` / `Hud` | Orthographic 2D panel & buttons + 3D-to-2D projected body labels (`glm::project`) |
| `Renderer` | Orchestrates the 6-stage frame order and manages per-body texture slots |

---

## 3. Rendering Pipeline (Frame Order)

```mermaid
flowchart LR
    A["1. Clear Color & Depth"] --> B["2. Opaque Bodies\n(Emissive Sun + Blinn-Phong Planets/Moons)"]
    B --> C["3. Instanced Asteroid Belt (2,200 rocks)\n& Alpha-Blended Orbit Lines"]
    C --> D["4. Starfield Skybox\n(GL_LEQUAL, Depth Write Off, pos.xyww)"]
    D --> E["5. Transparent Pass Sorted Back-to-Front\n(Saturn Rings & Earth Cloud Shell)"]
    E --> F["6. 2D Orthographic HUD\n(Projected 3D Labels + Corner Control Panel)"]
```

---

## 4. Technique-to-Topic Mapping

| Feature Implemented | Computer Graphics Concept Demonstrated | Source File(s) |
| --- | --- | --- |
| Moon → Earth → Sun & outer moons | Hierarchical transformations, isolated model matrices (`T * R_tilt * R_spin * S`) | [Planet.cpp](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/src/scene/Planet.cpp) |
| Orbit & bounded Fly cameras | View matrix (`glm::lookAt`), perspective projection (`glm::perspective`), spherical orbiting | [Camera.cpp](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/src/scene/Camera.cpp) |
| Sun point light & planet shading | Blinn-Phong (`ambient + diffuse + specular` with half-vector `H`), `uNormalMatrix` (`inverseTranspose`) | [blinn_phong.frag](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/assets/shaders/blinn_phong.frag) |
| Earth day/night, oceans, & clouds | Terminator `smoothstep` blending, specular masking, multi-layer alpha-blended shell | [blinn_phong.frag](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/assets/shaders/blinn_phong.frag), [clouds.frag](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/assets/shaders/clouds.frag) |
| Planet & moon surface maps | Spherical UV mapping, seam vertex duplication, mipmaps, anisotropic filtering, sRGB vs. linear gamma | [SphereGenerator.cpp](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/src/util/SphereGenerator.cpp), [Texture.cpp](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/src/core/Texture.cpp) |
| Saturn's rings & orbit lines | Alpha blending (`GL_SRC_ALPHA`, `GL_ONE_MINUS_SRC_ALPHA`), `glDepthMask(GL_FALSE)`, back-to-front draw sorting | [Rings.cpp](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/src/scene/Rings.cpp), [Renderer.cpp](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/src/render/Renderer.cpp) |
| Asteroid belt (2,200 rocks) | Hardware instancing (`glDrawElementsInstanced`), per-instance `mat4` VBO attributes (`glVertexAttribDivisor`) | [AsteroidBelt.cpp](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/src/scene/AsteroidBelt.cpp), [asteroid.vert](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/assets/shaders/asteroid.vert) |
| Milky Way starfield | `GL_TEXTURE_CUBE_MAP`, translation-stripped view matrix, far-plane `pos.xyww` + `GL_LEQUAL` | [Skybox.cpp](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/src/scene/Skybox.cpp), [skybox.vert](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/assets/shaders/skybox.vert) |
| Corner control panel & 3D labels | Orthographic 2D projection (`glm::ortho`), bitmap font atlas quads, `glm::project` world-to-screen mapping | [TextRenderer.cpp](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/src/render/TextRenderer.cpp), [Hud.cpp](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/src/render/Hud.cpp) |

---

## 5. Build, Verification & Known Limitations

* **Automated Unit Tests (`ctest`):** Verifies `SphereGenerator` vertex/index/normal/UV/tangent invariants, `SimClock` pause/reverse/scaling, and `computeHierarchyTransforms` parent-child isolation and clearance across scale modes.
* **GPU Smoke Test (`solar_system --smoke-test`):** Initializes an OpenGL 3.3 Core context, loads all shaders/textures/skybox/rings/asteroids/HUD, renders frames across scale & debug modes, and verifies `glGetError() == GL_NO_ERROR`.
* **Intentional Scope Choices:** Orbits are circular in the XZ plane rather than Keplerian ellipses or n-body gravity simulations, and scale is compressed (`Friendly` / `LessCompressed`) because true solar system distances (~23,500 Earth radii to the Sun) make planets sub-pixel invisible in standard perspective views.
