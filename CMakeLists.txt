cmake_minimum_required(VERSION 3.16)

project(FairyLights
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Provides the BUILD_TESTING option (ON by default) and enables CTest.
include(CTest)

# SDL_RenderGeometry, used to draw the crystal halos, requires SDL 2.0.18.
find_package(SDL2 2.0.18 REQUIRED)

option(FAIRY_LIGHTS_DEBUG_LOGS
    "Write [DEBUG] logs to the standard error stream" OFF)

# Game components shared by the executable and the automated tests, so
# they are compiled once with the same settings.
add_library(FairyLightsCore STATIC
    src/game/Game.cpp
    src/game/Lantern.cpp
    src/game/systems/LightingSystem.cpp
    src/game/systems/InteractionSystem.cpp
    src/game/objects/Switch.cpp
    src/game/objects/Exit.cpp
    src/game/objects/RechargeCrystal.cpp
)

target_include_directories(FairyLightsCore
    PUBLIC src
)

target_link_libraries(FairyLightsCore
    PUBLIC SDL2::SDL2
)

target_compile_definitions(FairyLightsCore
    PUBLIC FAIRY_LIGHTS_DEBUG_LOGS=$<BOOL:${FAIRY_LIGHTS_DEBUG_LOGS}>
)

add_executable(FairyLights
    src/main.cpp
)

target_link_libraries(FairyLights
    PRIVATE FairyLightsCore
)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
