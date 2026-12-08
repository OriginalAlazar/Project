# Solar System (OpenGL 3.3 Core)

Real-time interactive 3D model of the solar system in C++17 and modern shader-based OpenGL 3.3 Core.

## Prerequisites

- C++17 compiler (MSVC / Visual Studio 2022+, GCC 9+, or Clang 10+)
- CMake 3.20+
- Git (used by CMake `FetchContent` to download pinned GLFW and GLM)
- OpenGL 3.3 Core capable GPU driver (macOS supports OpenGL 3.3 via forward-compatibility up to 4.1)

## Build from a Clean Clone

```bash
git clone <repo-url> solar-system
cd solar-system
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

### Run the Application

On Linux/macOS:
```bash
./build/solar_system
```

On Windows (Visual Studio multi-config generator):
```powershell
.\build\Release\solar_system.exe
```

### Run Unit Tests (Headless CTest)

```bash
ctest --test-dir build --output-on-failure -C Release
```

## Controls

- **Arrow Keys** (or **Left/Right Mouse Drag**): Orbit / look smoothly around the focused body
- **Scroll Wheel** or **`+` / `-`** (also **W / S** in Orbit mode): Zoom in and out (clamped to min/max bounds)
- **0 / Home**: Reset camera to the Sun overview
- **1 – 9**: Focus and orbit a specific body (`1` Mercury, `2` Venus, `3` Earth, `4` Mars, `5` Jupiter, `6` Saturn, `7` Uranus, `8` Neptune, `9` Earth's Moon)
- **C**: Toggle between Orbit mode (default) and bounded Fly mode (`W/A/S/D` + `Q/E`, `Shift` boost)
- **M**: Toggle scale mode (`Friendly` ↔ `LessCompressed`)
- **O**: Toggle orbit lines on/off
- **L**: Toggle 3D planet labels on/off
- **H**: Collapse / expand the corner control panel
- **Tab**: Toggle optional cursor capture for Fly mode
- **Space**: Pause / resume simulation clock
- **[ / ]**: Slow down / speed up simulation time
- **R**: Reverse time direction
- **F1**: Toggle wireframe mode
- **Esc**: Release cursor / quit

## Project Structure

```text
solar-system/
├─ CMakeLists.txt
├─ external/            # Vendored glad and stb_image
├─ assets/
│  ├─ textures/
│  ├─ fonts/
│  └─ shaders/          # *.vert, *.frag
├─ src/
│  ├─ main.cpp
│  ├─ core/             # Window, Shader, Texture, Mesh, Framebuffer
│  ├─ scene/            # Camera, Planet, SolarSystem, Skybox, Rings, AsteroidBelt
│  ├─ render/           # Renderer, TextRenderer
│  └─ util/             # SphereGenerator, Config, SimClock
├─ tests/               # Headless CTest unit tests
└─ docs/                # Report, diagrams, credits.md
```

## Known Limitations

- Orbits are circular in the XZ plane rather than physically accurate n-body Keplerian ellipses.
- Planetary sizes and distances use a compressed visually friendly scale by default.
