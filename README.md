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

### Prototype 0.0.2 — Game Lifecycle

The project currently provides:

* C++17 project configuration
* CMake build system
* SDL2 initialization
* SDL window creation
* SDL renderer
* Basic event loop
* Black frame rendering
* Encapsulated game lifecycle
* RAII-based SDL resource management
* Proper resource cleanup

### Next Milestone

**Prototype 0.0.3 — Isometric Foundation**

The next milestone will establish the foundation required for the
2D isometric world, including:

* World coordinate system
* World-to-screen coordinate conversion
* Isometric tile representation
* Basic room geometry
* Isometric rendering
* Correct rendering order

The player will be implemented after this foundation is established.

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
