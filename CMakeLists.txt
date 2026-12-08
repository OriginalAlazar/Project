cmake_minimum_required(VERSION 3.20)
project(solar_system LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
include(CTest)

find_package(OpenGL REQUIRED)

# Pinned external dependencies (Section 3 & 9)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(glfw glm)

# Vendored GLAD (OpenGL 3.3 Core + KHR_debug + EXT_texture_filter_anisotropic)
add_library(glad STATIC
    external/glad/src/glad.c
)
target_include_directories(glad PUBLIC external/glad/include)

# Pure CPU logic library (no OpenGL/GLFW) so headless CTest runs cleanly
add_library(solar_core_cpu STATIC
    src/util/SimClock.cpp
    src/util/SphereGenerator.cpp
    src/scene/Planet.cpp
)
target_include_directories(solar_core_cpu PUBLIC src)
target_link_libraries(solar_core_cpu PUBLIC glm::glm)

# Main interactive application
add_executable(solar_system
    src/main.cpp
    src/core/Window.cpp
    src/core/Shader.cpp
    src/core/Mesh.cpp
    src/core/Texture.cpp
    src/scene/Camera.cpp
    src/scene/SolarSystem.cpp
    src/scene/Skybox.cpp
    src/scene/Rings.cpp
    src/scene/AsteroidBelt.cpp
    src/render/Renderer.cpp
    src/render/TextRenderer.cpp
    src/render/Hud.cpp
)
target_include_directories(solar_system PRIVATE
    src
    external/stb
)
target_compile_definitions(solar_system PRIVATE
    GLFW_INCLUDE_NONE
    SOLAR_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)
target_link_libraries(solar_system PRIVATE
    solar_core_cpu
    glad
    glfw
    glm::glm
    OpenGL::GL
)

if(MSVC)
    target_compile_options(solar_core_cpu PRIVATE /W4)
    target_compile_options(solar_system PRIVATE /W4)
else()
    target_compile_options(solar_core_cpu PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(solar_system PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Headless CTest unit tests (SphereGenerator, SimClock, Hierarchy)
if(BUILD_TESTING)
    add_executable(solar_tests tests/test_main.cpp)
    target_link_libraries(solar_tests PRIVATE solar_core_cpu)
    add_test(NAME solar_unit_tests COMMAND solar_tests)
endif()
