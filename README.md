# 🏮 Fairy Lights

A small 2D isometric puzzle game about light, darkness, and resource management.

> The light is your friend.  
> The light is your weapon.  
> The light is running out.

## About

Fairy Lights is an experimental game project developed from scratch using C++ and SDL2, without a traditional game engine.

The game is presented in a 2D isometric perspective and focuses on limited visibility, light management, exploration, and puzzle solving.

The main goal is to explore whether a simple gameplay concept based on limited visibility and light management can be fun.

## Tech Stack

- C++17
- SDL2
- CMake
- Git
- GitHub Actions

## Current Status

### Prototype 0.0.6 — Lantern & Visibility

The project currently provides:

- C++17 project configuration
- CMake build system
- SDL2 initialization and resource management
- Encapsulated game lifecycle
- Main game loop and event processing
- World coordinate system
- World-to-screen isometric coordinate conversion
- Isometric tile representation
- Basic `8 × 6` room
- Floor representation and room boundaries
- Isometric walls with basic height
- Defined and visually represented room exit
- Player world position and rendering
- Keyboard movement using WASD
- Frame-independent movement using delta time
- Normalized diagonal movement
- Basic room boundary constraints
- Exit proximity detection and victory condition
- Player-centered radial lighting
- Smooth transition between illuminated and dark areas
- Darkness overlay rendered over the game world
- Independent `LightingSystem` component

The current prototype renders an `8 × 6` isometric room using `64 × 32` tiles.

The player can move around the room, illuminate the surrounding area, and reach the exit to complete the prototype.

The lighting system currently uses a radial darkness mask centered on the player's screen position. The mask is generated using a smooth intensity curve and rendered as an SDL2 texture.

The room and player are still represented using basic SDL2 primitives. Visual assets, puzzle mechanics, and additional lighting abilities remain future development goals.

### Completed Milestones

#### Prototype 0.0.2 — Game Lifecycle

Established the basic application structure and SDL2 lifecycle.

- SDL2 initialization
- Window creation
- Renderer creation
- Main game loop
- Event processing
- Rendering pipeline
- Resource cleanup
- `Game` class responsible for application lifecycle

#### Prototype 0.0.3 — Isometric Foundation

Established the foundation required to represent and render the game world using a 2D isometric perspective.

- World coordinates independent from screen coordinates
- World-to-screen coordinate conversion
- Isometric tile projection
- Basic `10 × 8` test world
- Isometric tile rendering
- Correct frame rendering order

#### Prototype 0.0.4 — Basic Room

Transformed the isometric test grid into the first recognizable game room.

- `8 × 6` room dimensions
- Floor and boundary distinction
- Basic wall height
- Isometric wall geometry
- Defined exit coordinates
- Visually highlighted exit
- Room geometry built using SDL2 primitives

#### Prototype 0.0.5 — Player

Introduced the first playable interaction with the room.

- Player world position
- Temporary player rendering
- WASD movement
- Frame-independent movement using delta time
- Normalized diagonal movement
- Basic room boundary constraints
- Exit proximity detection
- Basic victory condition

#### Prototype 0.0.6 — Lantern & Visibility

Introduced the first implementation of the game's defining visual mechanic.

- Player-centered light source
- Radial light mask
- Smooth light-to-dark transition
- Darkness overlay using an SDL2 streaming texture
- Independent `LightingSystem` component
- Integration with the game rendering pipeline
- SDL resource management and error reporting

### Next Milestone

#### Prototype 0.0.7 — Interaction & Environment

The next milestone focuses on introducing basic interactions between the player and the environment.

Planned improvements include:

- Define interaction mechanics and activation rules
- Implement a basic interaction system
- Introduce interactive environment objects
- Implement an exit mechanism that can be revealed or unlocked
- Integrate interactions with existing lighting and visibility systems
- Validate the interaction and environment systems

The objective is to introduce the first meaningful environmental puzzle while keeping the implementation simple and consistent with the existing architecture.

## Development Rules

1. Make the game fun as soon as possible.
2. Start with the idea we can finish.
3. If it isn't necessary, it doesn't belong.
4. Don't build a game engine.
5. Even small projects deserve proper engineering practices.

## How to Build

### Requirements

- C++17 compatible compiler
- CMake 3.16 or newer
- SDL2 development libraries
- Git

On Ubuntu, install the required packages:

```bash
sudo apt update
sudo apt install build-essential cmake libsdl2-dev git
```

### Clone the repository

```bash
git clone git@github.com:mauArtavia/FairyLights.git
cd FairyLights
```

### Configure and build

```bash
cmake -S . -B build
cmake --build build
```

### Run

```bash
./build/FairyLights
```

## Continuous Integration

Fairy Lights uses GitHub Actions to automatically validate the project build.

The CI workflow runs on:

- Pushes to the `main` branch
- Pull requests targeting the `main` branch

The workflow uses Ubuntu 24.04, installs the required development dependencies, configures the project using CMake, and builds the executable.

This helps ensure that changes can be compiled in a clean environment.

## License

See the `LICENSE` file for licensing terms.

## Architecture

Fairy Lights is built without a traditional game engine.

SDL2 provides low-level functionality such as window management, input handling, rendering, and platform abstractions.

Game-specific systems are implemented by the project itself.

The `Game` class coordinates the main application lifecycle, including SDL initialization, the game loop, event processing, rendering, and resource cleanup.

The game world uses logical world coordinates that are converted to screen coordinates through an isometric projection before being rendered by SDL2.

The `LightingSystem` is responsible for generating and rendering the radial darkness overlay. It is kept separate from the main game class to isolate lighting-related functionality and resource management.

The current room geometry and player logic remain inside the existing game structure until additional complexity justifies further separation.

The architecture will intentionally evolve alongside the prototype instead of being fully designed in advance.

## Project Structure

```text
FairyLights/
├── .github/
│   └── workflows/
│       └── ci.yml
├── assets/
├── src/
│   ├── main.cpp
│   └── game/
│       ├── Game.cpp
│       ├── Game.h
│       └── systems/
│           ├── LightingSystem.cpp
│           └── LightingSystem.h
├── .vscode/
│   └── settings.json
├── .clang-format
├── .gitignore
├── CMakeLists.txt
├── LICENSE
└── README.md
```

---

<div align="center" style="font-size: 10px;">
  <i>@mArtavia.Dev - Mauricio Artavia Monge</i>
</div>
