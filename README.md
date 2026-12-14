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

### Prototype 0.0.8 — Light & Resource Management

FL-02 — Implement Lantern Energy System is implemented. The lantern now has a limited energy supply that drains during active gameplay, and the game can be paused.

FL-08 — Implement Room Restart is implemented. The player can restart the room after an explicit confirmation, restoring its initial state.

FL-03 — Integrate Energy with Lighting System is implemented. The lantern's light now dims as its energy drains, and object visibility and interaction follow the dimmed light.

FL-04 — Implement Recharge Crystals is implemented. The room contains a single-use crystal that recovers part of the lantern's missing energy.

FL-05 — Crystal Visual Behavior is implemented. Crystals glow and have a soft halo whose brightness follows the light they receive.

FL-06 — HUD & Depleted State is implemented. An energy bar shows the lantern's charge and warns when it runs low, and a small residual glow marks the player's position once the lantern is depleted.

FL-07 — Testing, Quality & CI is implemented. Unit and integration tests run with CTest, the game pauses automatically while its window is inactive, and a CI workflow builds, tests and checks the formatting of every change.

FL-07.4 — Manual Validation is complete. The 12 manual tests of the [manual validation checklist](docs/testing/manual-validation.md) were executed in the real game and passed. They complement the 98 automated test cases (63 unit and 35 integration).

#### Scope of 0.0.8

Prototype 0.0.8 covers the lantern energy system, the energy-dependent lighting, recharge crystals, the energy HUD, the depleted state, and their integration in a single fixed room. Its 98 automated test cases pass, both locally and in GitHub Actions, with debug logs disabled and enabled, and its 12 manual tests were executed and passed. The lantern always starts with the default initial energy of 100 units, and the room's single crystal has a fixed position and color.

Level-specific initial energy and crystal placement, described in the design document, are outside the current scope and reserved for a later milestone. They are not implemented.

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
- Player-centered radial lighting
- Smooth transition between illuminated and dark areas
- Darkness overlay rendered over the game world
- Independent `LightingSystem` component
- Analytical light intensity queries based on the same light model as the overlay
- Single-press interaction using the `E` key
- Independent `InteractionSystem` component
- Common `InteractiveObject` interface
- Reversible switch with `Inactive` and `Active` states
- Exit with `Locked` and `Unlocked` states
- Exit unlocked only while the switch is active
- Escape through explicit interaction with the unlocked exit
- Light-dependent object visibility
- Light-dependent interaction requirements
- Independent `Lantern` energy model
- Default maximum and initial lantern energy of 100 units
- Continuous energy drain of 0.20 units per second, independent of player movement
- Partial recharges based on a fraction of the missing energy
- Recharge results rounded up to the next tenth, unless already an exact tenth
- Low-energy state at or below 20% of maximum energy
- Depleted state at zero energy
- Energy reset to its initial value
- Energy-dependent light intensity following a smooth, monotone curve, with a constant light radius
- No functional light when the lantern is depleted
- Single-use recharge crystals collected with `E`, in five types recovering 10%, 25%, 50%, 75%, or 100% of the missing energy
- Crystal glow and halo, purely visual, brightening with the light received at the crystal
- Energy HUD bar with a low-energy mark, warning colors and a `!` indicator while energy is low
- Residual glow beneath the player while the lantern is depleted, purely visual
- Pause and resume using the `P` key
- Automatic pause while the window is unfocused or minimized
- Full room restart using the `R` key, confirmed with `Enter` or cancelled with `Esc`

The current prototype renders an `8 × 6` isometric room using `64 × 32` tiles.

The player can move around the room and illuminate the surrounding area. To escape, the player must activate the switch, walk to the exit, and press `E` to use it. Turning the switch off locks the exit again, and reaching the exit is not enough to escape on its own.

The lighting system uses a radial darkness mask centered on the player's screen position. The mask is generated using a smooth intensity curve and rendered as an SDL2 texture. The same curve is used to answer light intensity queries, which decide whether objects are visible and whether they can be used.

Objects are only visible when the light intensity at their position meets their visibility requirement. Their interaction requirements are evaluated independently. The switch must be lit to be seen and used, and it keeps its state while hidden in the dark. The exit is only drawn when lit, but it can be used even in darkness.

The lantern drains energy every frame while the game is active, whether or not the player moves. A fully charged lantern takes about 500 seconds (8 minutes and 20 seconds) to deplete. Recharges recover a fraction of the missing energy rather than of the maximum capacity, and never exceed the maximum.

Pressing `P` pauses or resumes the game. While paused, energy drain, player movement, interactions, mechanisms, and timers stop, while rendering and event processing continue, so the window can still be closed. Time spent paused is never drained when the game resumes.

The game also pauses automatically while its window loses the focus or is minimized, and resumes once the window is focused and restored again. The automatic pause is independent of `P`: if the game was paused with `P`, it stays paused when the window becomes active again, and only `P` resumes it. The frame that resumes from the automatic pause does not drain any energy, so the time the window spent inactive is never consumed. The restart confirmation works the same way during an automatic pause; a restart clears only the manual pause.

Pressing `R` opens a restart confirmation, shown in the window title, even while the game is paused. While it is open, gameplay and energy drain stop and only `Enter` and `Esc` are handled. `Enter` restores the player's starting position, the lantern's initial energy, the switch, the exit, the recharge crystal, and the locked-exit feedback, and leaves the game unpaused. `Esc` closes the confirmation without changing anything, keeping the previous pause state.

The lantern's light intensity depends on its remaining energy. It stays strong during most of the charge and fades as the lantern approaches depletion, following the conservative curve of the design document, while the light radius stays the same. The dimmed light is used both for the darkness overlay and for the light queries, so objects become hidden and unusable as the light fades. A depleted lantern provides no functional light: the room is covered by the regular maximum darkness, the switch cannot be seen or used, and the player can still move and use the exit, which works in darkness.

The room contains one blue recharge crystal near its far corner. Pressing `E` next to it recovers 25% of the missing energy and the crystal disappears; it can only be used once per attempt. A crystal is never consumed while the lantern is full, needs no light to be used, and stays visible in complete darkness. It is drawn as a blue diamond with a soft halo: in darkness it keeps 40% of its brightness, and it brightens up to its full color as the lantern's light on it grows, so it depends on both the lantern's energy and its distance. The glow and halo are purely visual: they do not light anything up, reveal objects, or change what can be used.

An energy bar in the top-left corner shows the lantern's current energy at all times, including while paused. A small mark on the bar shows the low-energy threshold (20%). While the energy is at or below that threshold and above zero, the bar turns orange, its border turns red, and a `!` appears next to it, without blinking. When the lantern is depleted, the bar is empty, its border turns dim red and the `!` disappears. A depleted lantern also leaves a small warm glow on the floor beneath the player, so the player's position stays readable in total darkness. The glow is purely visual: it does not light anything up, reveal the switch, or enable any interaction, and it disappears as soon as the lantern is recharged. If the lantern runs too low before the switch is activated, the crystal recovers part of it, and restarting the room with `R` restores both the lantern and the crystal.

The room, player, and objects are still represented using basic SDL2 primitives. Visual assets and additional lighting abilities remain future development goals.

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

#### Prototype 0.0.7 — Interaction & Environment

Introduced the first environmental puzzle, connecting the player, the room, and the lighting system.

- Interaction mechanics and activation rules
- `InteractionSystem` selecting the closest eligible object within range
- Single-press interaction using the `E` key
- `InteractiveObject` interface with independent light requirements for visibility and interaction
- Reversible switch with `Inactive` and `Active` states
- Exit that is locked by default and unlocked while the switch is active
- Escape requiring explicit interaction, replacing the previous proximity-based exit
- Visual feedback for switch and exit states, including attempts to use a locked exit
- Analytical light intensity queries in `LightingSystem`
- Object visibility and interaction integrated with lighting
- Functional validation of the interaction and environment systems

#### Prototype 0.0.8 — Light & Resource Management

Turned light into a limited resource the player has to manage, in a single fixed room.

- Lantern energy with continuous drain, low-energy and depleted states
- Energy-dependent light intensity following a conservative curve, with a constant radius
- Single-use recharge crystals recovering a fraction of the missing energy
- Crystal glow and halo, purely visual
- Energy HUD with a low-energy warning, and a residual glow while depleted
- Manual pause, automatic pause while the window is inactive, and room restart with confirmation
- Categorized debug logs
- Unit and integration tests with CTest, and a CI workflow checking formatting and building and testing with debug logs disabled and enabled
- Manual validation of the milestone: 12/12 manual tests passed

Level-specific initial energy and crystal placement were left out of this milestone (see [Next Steps](#next-steps)).

### Next Steps

Level-specific initial energy and crystal placement, described in the [Lantern Energy System](docs/design/lantern-energy.md) design document, are reserved for a later milestone (see [Scope of 0.0.8](#scope-of-008)).

## Development Rules

1. Make the game fun as soon as possible.
2. Start with the idea we can finish.
3. If it isn't necessary, it doesn't belong.
4. Don't build a game engine.
5. Even small projects deserve proper engineering practices.

## How to Build

### Requirements

- C++17 compatible compiler
- CMake 3.16 or newer (3.20 or newer to run the tests with `ctest --test-dir`)
- SDL2 development libraries, version 2.0.18 or newer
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

### Run the tests

The automated tests live in `tests/` and use CTest, without external test frameworks. They are built together with the game, unless the build is configured with `-DBUILD_TESTING=OFF`, and they need no display or GPU.

- **Unit tests** (label `unit`) cover each component through its public API, without SDL.
- **Integration tests** (label `integration`, `GameIntegrationTests`) drive the real game frame by frame with SDL's dummy video driver and software renderer, simulated key presses and a fixed frame time.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

To run only one kind of test, filter by label: `ctest --test-dir build -L unit` or `ctest --test-dir build -L integration`.

The tests do not depend on debug logs, so the same commands work after configuring with `-DFAIRY_LIGHTS_DEBUG_LOGS=ON`.

Each test executable can also be run on its own, and accepts the name of a single test case:

```bash
./build/tests/LanternTests
./build/tests/LanternTests drainStopsAtZero
./build/tests/GameIntegrationTests completeRoom
```

### Manual validation

The automated tests do not judge how the game looks and feels, or how it reacts to a real keyboard and window manager. The [manual validation checklist](docs/testing/manual-validation.md) covers those aspects, with exact steps, expected results and a results table. All 12 manual tests were executed and passed.

### Controls

| Key             | Action                                  |
| --------------- | --------------------------------------- |
| `W` `A` `S` `D` | Move                                    |
| `E`             | Interact / collect a crystal            |
| `P`             | Pause / resume                          |
| `R`             | Restart the room (asks to confirm)      |
| `Enter`         | Confirm the restart                     |
| `Esc`           | Cancel the restart                      |

### Debug Logs

Debug logs are disabled by default. To enable them, configure the build with the `FAIRY_LIGHTS_DEBUG_LOGS` option:

```bash
cmake -S . -B build -DFAIRY_LIGHTS_DEBUG_LOGS=ON
cmake --build build
```

Logs are written to the standard error stream, one line per event:

```text
[DEBUG] [Game] Room restart requested.
[DEBUG] [Lantern] Energy level 85%: 85.0 (85.0%), intensity 0.99.
[DEBUG] [RechargeCrystal] Crystal consumed: Blue (25%).
[DEBUG] [Lantern] Recharge 25%: 50.0 -> 62.5.
```

Without the option, the logging code is compiled out and the game prints only its messages for the player.

## Continuous Integration

Fairy Lights uses GitHub Actions to automatically validate the project build.

The CI workflow runs on:

- Pushes to the `main` branch
- Pull requests targeting the `main` branch

The workflow uses Ubuntu 24.04 and, in a clean environment:

1. Checks the formatting of every tracked C++ source, header and test with `clang-format`.
2. Configures and builds a Release build with tests enabled and debug logs disabled, then runs every test with CTest.
3. Configures and builds a Release build with tests and debug logs enabled, then runs every test again.

The workflow fails if the formatting check, either build, or any test fails.

To run the formatting check locally:

```bash
git ls-files -z '*.cpp' '*.h' | xargs -0 clang-format --dry-run -Werror
```

## License

See the `LICENSE` file for licensing terms.

## Architecture

Fairy Lights is built without a traditional game engine.

SDL2 provides low-level functionality such as window management, input handling, rendering, and platform abstractions.

Game-specific systems are implemented by the project itself.

The game world uses logical world coordinates that are converted to screen coordinates through an isometric projection before being rendered by SDL2. The shared `Vector2` type represents positions in both coordinate spaces.

### Game

The `Game` class coordinates the main application lifecycle, including SDL initialization, the game loop, event processing, rendering, and resource cleanup.

It also coordinates the systems and room objects:

- Moves the lantern light to the player's position after each movement update
- Forwards `E` key presses to the `InteractionSystem`, together with a light intensity callback
- Converts world positions to screen positions before querying the `LightingSystem`
- Applies the room rule that unlocks the exit while the switch is active
- Draws only the objects that receive enough light to be visible
- Owns the `Lantern`, drains it every active frame, and passes its light intensity to the `LightingSystem`
- Recharges the lantern when a crystal is collected and updates the lighting at once
- Toggles the manual pause with `P`, pauses automatically while the window is unfocused or minimized, and skips gameplay updates while either pause is active
- Restarts the room after a confirmation, resetting the player, the lantern, the switch, the exit, the recharge crystals, and the locked-exit feedback in place
- Draws the energy HUD from the lantern's current state, and the player's residual glow while the lantern is depleted

### Lantern

The `Lantern` class models the lantern's energy supply: maximum, initial, and current energy, continuous drain, partial recharges, reset, and the low-energy and depleted states.

It also converts its energy into a normalized light intensity, using a monotone cubic interpolation (PCHIP) of the conservative intensity curve.

It only holds energy values and that intensity. It does not depend on SDL, `Game`, the `LightingSystem`, or the `InteractionSystem`.

### LightingSystem

The `LightingSystem` is responsible for generating and rendering the radial darkness overlay.

Its light source has an intensity multiplier between 0 and 1, which `Game` sets from the lantern every update. The multiplier scales the light everywhere without changing its radius.

It also exposes an analytical light intensity query for screen positions. The query and the overlay share the same effective intensity calculation, so they always agree, and the query never samples the overlay texture.

It does not depend on `Game`, the `InteractionSystem`, or the room objects.

### InteractionSystem

The `InteractionSystem` owns the interactive objects and resolves interaction requests.

When the player presses `E`, it selects the closest object that is available, within interaction range, and lit enough to meet its interaction requirement. An object that does not meet its conditions never blocks the selection of another valid object.

It receives light information through a callback supplied by `Game`, so it does not depend on SDL, `Game`, or the `LightingSystem`.

### InteractiveObject

`InteractiveObject` is the common interface for objects the player can use. It defines the object's position, availability, and interaction behavior.

Each object can declare two independent light requirements: one to be visible and one to be used. By default, objects require no light.

### Switch

`Switch` is a reversible switch that toggles between `Inactive` and `Active` on each interaction.

It requires light to be visible and a higher light level to be used. Its state is preserved while it is hidden in the dark. `reset()` returns it to `Inactive` when the room restarts.

### Exit

`Exit` has `Locked` and `Unlocked` states. Interacting with an unlocked exit lets the player escape, while interacting with a locked exit only produces feedback. The exit can be interacted with regardless of its visibility, including in complete darkness.

It requires light to be visible, but it can be used even in darkness. `reset()` locks it again and clears its escape and locked-attempt flags when the room restarts.

`Switch` and `Exit` do not know about each other. The relationship between them is defined only by `Game`.

### RechargeCrystal

`RechargeCrystal` is a single-use object of one of five types (`Green`, `Blue`, `Yellow`, `Red`, `Purple`), each recovering a different fraction of the missing energy.

It needs no light to be visible or used. It only accepts interaction while it is available and `Game` reports that the lantern is missing energy, so a full lantern never consumes it and it never blocks another object. Collecting it is reported through `consumeCollection()`, and `Game` applies the recharge to the `Lantern`. `reset()` makes it available again when the room restarts.

It does not depend on SDL, `Game`, the `Lantern`, or the `LightingSystem`. `Game` draws it above the darkness overlay, with a brightness and halo based on the light received at its position, and skips it when its halo lies completely outside the visible area.

### Logging

`Log.h` provides the `FL_LOG_DEBUG(category, message)` macro, which writes `[DEBUG] [Category] Message` lines to the standard error stream when the `FAIRY_LIGHTS_DEBUG_LOGS` CMake option is enabled. It has no dependencies beyond the C++ standard library.

Each class or system logs under its own category: `Game`, `Lantern`, `Lighting`, `Interaction`, `Switch`, `Exit`, and `RechargeCrystal`. Every feature logs its events and state changes from the start, such as pauses, restarts, interactions, object state changes, recharges, and lantern energy crossing each 5% level. Nothing is logged every frame: continuous updates, rendering, and repeated queries are never logged, and state setters called every frame only log actual changes.

Messages for the player stay on the standard output, separate from the debug logs.

### Ownership

The `InteractionSystem` owns the room objects. `Game` keeps non-owning pointers to read their states for rendering and to coordinate the switch, the exit, and the recharge crystals.

The current room geometry, room layout, and player logic remain inside the existing game structure until additional complexity justifies further separation.

The architecture will intentionally evolve alongside the prototype instead of being fully designed in advance.

## Project Structure

```text
FairyLights/
├── .github/
│   └── workflows/
│       └── ci.yml
├── docs/
│   ├── design/
│   │   └── lantern-energy.md
│   └── testing/
│       └── manual-validation.md
├── src/
│   ├── main.cpp
│   └── game/
│       ├── Game.cpp
│       ├── Game.h
│       ├── Lantern.cpp
│       ├── Lantern.h
│       ├── Log.h
│       ├── Vector2.h
│       ├── objects/
│       │   ├── Exit.cpp
│       │   ├── Exit.h
│       │   ├── InteractiveObject.h
│       │   ├── RechargeCrystal.cpp
│       │   ├── RechargeCrystal.h
│       │   ├── Switch.cpp
│       │   └── Switch.h
│       └── systems/
│           ├── InteractionSystem.cpp
│           ├── InteractionSystem.h
│           ├── LightingSystem.cpp
│           └── LightingSystem.h
├── tests/
│   ├── CMakeLists.txt
│   ├── TestSupport.h
│   ├── LanternTests.cpp
│   ├── LightingSystemTests.cpp
│   ├── InteractionSystemTests.cpp
│   ├── InteractiveObjectsTests.cpp
│   └── GameIntegrationTests.cpp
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
