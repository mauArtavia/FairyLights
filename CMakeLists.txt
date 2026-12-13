cmake_minimum_required(VERSION 3.16)

project(FairyLights
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# SDL_RenderGeometry, used to draw the crystal halos, requires SDL 2.0.18.
find_package(SDL2 2.0.18 REQUIRED)

option(FAIRY_LIGHTS_DEBUG_LOGS
    "Write [DEBUG] logs to the standard error stream" OFF)

add_executable(FairyLights
    src/main.cpp
    src/game/Game.cpp
    src/game/Lantern.cpp
    src/game/systems/LightingSystem.cpp
    src/game/systems/InteractionSystem.cpp
    src/game/objects/Switch.cpp
    src/game/objects/Exit.cpp
    src/game/objects/RechargeCrystal.cpp
)

target_link_libraries(FairyLights
    PRIVATE SDL2::SDL2
)

target_compile_definitions(FairyLights
    PRIVATE FAIRY_LIGHTS_DEBUG_LOGS=$<BOOL:${FAIRY_LIGHTS_DEBUG_LOGS}>
)