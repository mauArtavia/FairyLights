# 🏮 Fairy Lights

A small 2D isometric puzzle game about light, darkness, and resource management.

> The light is your friend.
> The light is your weapon.
> The light is running out.

## About

Fairy Lights is an experimental game project developed from scratch
using C++ and SDL2, without a traditional game engine.

The game is presented in a 2D isometric perspective and focuses on
limited visibility, light management, exploration, and puzzle solving.

The main goal is to explore whether a simple gameplay concept based
on limited visibility and light management can be fun.

## Tech Stack

* C++17
* SDL2
* CMake
* Git

## Current Status

### Prototype 0.0.5 — Player

The project currently provides:

* C++17 project configuration
* CMake build system
* SDL2 initialization
* SDL window creation
* SDL renderer
* Basic event loop
* Encapsulated game lifecycle
* RAII-based SDL resource management
* World coordinate system
* World-to-screen isometric coordinate conversion
* Isometric tile representation
* Basic `8 × 6` room
* Floor representation
* Room boundaries
* Isometric walls with basic height
* Defined room exit
* Visual exit representation
* Correct rendering order
* Player world position
* Temporary player representation
* Keyboard movement using WASD
* Frame-independent movement using delta time
* Normalized diagonal movement
* Basic room boundary constraints
* Exit proximity detection
* Basic victory condition

The current prototype renders a basic `8 × 6` isometric room using
`64 × 32` tiles.

The player can move around the room and reach the exit to complete
the prototype.

The player and room are currently represented using basic SDL2
primitives. Visual assets and the lighting system will be introduced
in later milestones.

### Completed Milestones

#### Prototype 0.0.2 — Game Lifecycle

Established the basic application structure and SDL2 lifecycle.

* SDL2 initialization
* Window creation
* Renderer creation
* Main game loop
* Event processing
* Rendering pipeline
* Resource cleanup
* `Game` class responsible for application lifecycle

#### Prototype 0.0.3 — Isometric Foundation

Established the foundation required to represent and render the game
world using a 2D isometric perspective.

* World coordinates independent from screen coordinates
* World-to-screen coordinate conversion
* Isometric tile projection
* Basic `10 × 8` test world
* Isometric tile rendering
* Correct frame rendering order

#### Prototype 0.0.4 — Basic Room

Transformed the isometric test grid into the first recognizable
game room.

* `8 × 6` room dimensions
* Floor and boundary distinction
* Basic wall height
* Isometric wall geometry
* Defined exit coordinates
* Visually highlighted exit
* Room geometry built using SDL2 primitives

#### Prototype 0.0.5 — Player

Introduced the first playable interaction with the room.

* Player world position
* Temporary player rendering
* WASD movement
* Frame-independent movement using delta time
* Normalized diagonal movement
* Basic room boundary constraints
* Exit proximity detection
* Basic victory condition

### Next Milestone

**Prototype 0.0.6 — Lantern & Visibility**

The next milestone will introduce the defining mechanic of Fairy Lights:

* Player lantern
* Limited visibility around the player
* Dark room environment
* Light radius
* Basic light masking
* Initial exploration under limited visibility

The goal is to test the core gameplay concept:

> **Is it fun to explore and escape a room when you can only see what your lantern illuminates?**

## Development Rules

1. Make the game fun as soon as possible.
2. Start with the idea we can finish.
3. If it isn't necessary, it doesn't belong.
4. Don't build a game engine.
5. Even small projects deserve proper engineering practices.

## How to Build

Coming soon.

## License

TBD

## Architecture

Fairy Lights is built without a traditional game engine.

SDL2 provides low-level functionality such as window management,
input handling, rendering, and other platform abstractions.

Game-specific systems are implemented by the project itself.

The `Game` class currently coordinates the main application lifecycle,
including SDL initialization, the game loop, event processing,
rendering, and resource cleanup.

The game world uses logical world coordinates that are converted to
screen coordinates through an isometric projection before being
rendered by SDL2.

The current room is represented using a minimal set of world
coordinates and constants. Room geometry, player logic, and rendering
remain inside the existing game structure until additional complexity
justifies further separation.

The architecture will intentionally evolve alongside the prototype
instead of being fully designed in advance.

## Project Structure

```text
FairyLights/
├── assets/
├── src/
│   ├── main.cpp
│   └── game/
│       ├── Game.cpp
│       └── Game.h
├── .gitignore
├── CMakeLists.txt
└── README.md
```

---

<div align="center" style="font-size: 10px;">
  <i> @mArtavia.Dev - Mauricio Artavia Monge </i>
</div>
