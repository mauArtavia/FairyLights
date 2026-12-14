# Lantern Energy System

**Project:** Fairy Lights  
**Prototype:** 0.0.8 — Light & Resource Management  
**Status:** Design approved — Initial balance values pending playtesting

---

## 1. Overview

The lantern is the player's primary source of functional illumination. It operates using a limited energy supply that continuously decreases while the level is actively running.

The player must manage this resource to explore the environment, interact with objects, solve puzzles, and reach the exit.

Energy management is intended to introduce strategic decisions and exploration tension without turning every level into a strict countdown.

The system must support different level durations and difficulties through level-specific initial energy and recharge crystal placement.

> **Scope of Prototype 0.0.8:** level-specific initial energy and crystal placement are deferred to a later milestone and are not implemented. Prototype 0.0.8 uses the default initial energy of 100 units and a single fixed room (see Section 18.4).

## 2. Energy Model

The lantern maintains two primary values:

- `currentEnergy`: The amount of energy currently available.
- `maxEnergy`: The maximum energy capacity.

For the initial implementation, the maximum capacity is 100 units.

### 2.1 Energy Constraints

The following invariant must always hold:

$[
0 \leq currentEnergy \leq maxEnergy
]$

Energy must never become negative or exceed the maximum capacity.

### 2.2 Initial Energy

Initial energy is configurable per level.

A level may start with any energy percentage between 0% and 100%, inclusive.

Examples:

| Initial Energy | Possible Level Design Intent                        |
| -------------: | --------------------------------------------------- |
|           100% | Standard exploration                                |
|            75% | Moderate resource limitation                        |
|            50% | Resource-conscious exploration                      |
|            25% | Limited initial resources                           |
|             5% | Beginning in near-total darkness                    |
|             0% | Finding a recharge source is an immediate objective |

The system must not assume that every level starts with a fully charged lantern.

Initial energy must be restored when restarting a level.

> **Scope of Prototype 0.0.8:** level-specific initial energy and crystal placement are deferred to a later milestone and are not implemented. Prototype 0.0.8 uses the default initial energy of 100 units and a single fixed room (see Section 18.4).

## 3. Energy Consumption

Energy is consumed continuously while the level is actively running.

Consumption is independent of player movement. Standing still does not stop energy consumption.

### 3.1 Consumption Formula

Energy consumption must be frame-rate independent and calculated using delta time.

$[
E_{new}=\max(0,E_{current}-r\cdot\Delta t)
]$

Where:

- $E_{current}$: Current energy.
- $r$: Energy consumption rate per second.
- $\Delta t$: Elapsed frame time.
- $E_{new}$: Updated energy.

### 3.2 Game States

Energy consumption is determined by the game's active state.

| Game State                 | Energy Consumption |
| -------------------------- | ------------------ |
| Active gameplay            | Enabled            |
| Pause menu                 | Disabled           |
| Inventory (future feature) | Disabled           |
| Main menu                  | Disabled           |
| Loading screen             | Disabled           |

Opening the future inventory must behave like pausing the game: gameplay updates and energy consumption stop until the inventory is closed.

This is a future design requirement and is not part of Prototype 0.0.8 implementation.

### 3.3 Depletion

When energy reaches zero:

- Consumption stops having any further effect.
- Energy remains clamped at zero.
- Functional lantern illumination disappears completely.
- The player can continue moving and exploring.
- The player can still interact with objects that do not require illumination.
- Objects requiring light cannot be interacted with unless their illumination requirements are satisfied.

Energy depletion must never permanently prevent the player from recovering.

## 4. Energy and Lighting Relationship

The lantern's illumination intensity depends on its remaining energy.

The illumination radius remains constant regardless of energy level.

Only illumination intensity changes.

### 4.1 Conservative Intensity Curve

The selected behavior is a conservative lighting curve.

The lantern maintains relatively strong illumination during most of its charge and becomes noticeably weaker as energy approaches depletion.

The following reference points define the initial curve:

| Remaining Energy | Functional Light Intensity |
| ---------------: | -------------------------: |
|             100% |                       100% |
|              75% |                        97% |
|              50% |                        90% |
|              25% |                        65% |
|              10% |                        35% |
|               5% |                        20% |
|               0% |                         0% |

These values are initial balance parameters and may change after playtesting.

Intermediate values should be interpolated smoothly between reference points.

### 4.2 Lighting Consistency

Rendered lighting and analytical lighting queries must use the same effective intensity calculation.

This preserves consistency between:

- The visible lighting and darkness overlay.
- Object visibility calculations.
- Interaction eligibility checks.

An object must not appear sufficiently illuminated visually while the analytical lighting system considers it to be in darkness, or vice versa.

### 4.3 Residual Player Glow

When the lantern is depleted, a small residual glowing sphere remains visible directly beneath the player.

This glow is purely visual.

It must not:

- Contribute to functional illumination.
- Reveal switches or other interactive objects.
- Satisfy object visibility requirements.
- Satisfy interaction light requirements.

The residual glow is independent of the functional lighting calculations.

## 5. Low Energy and Depleted States

The lantern has three conceptual energy states.

| State      | Condition                              | Behavior                         |
| ---------- | -------------------------------------- | -------------------------------- |
| Normal     | Energy above 20%                       | Normal HUD appearance            |
| Low Energy | Energy at or below 20%, but above zero | Low-energy warning               |
| Depleted   | Energy equals zero                     | Functional illumination disabled |

The low-energy threshold is configurable.

The initial threshold is 20% of maximum capacity.

The HUD must update continuously as energy changes.

## 6. Recharge Crystals

Recharge crystals are the primary energy recovery mechanism.

They are single-use interactive objects placed throughout levels.

The player must approach a crystal within interaction range and press `E` to collect it.

Crystals do not recharge the lantern automatically.

### 6.1 Crystal Types

Each crystal color represents a different recovery percentage.

| Crystal Color | Energy Recovery |
| ------------- | --------------: |
| Green         |             10% |
| Blue          |             25% |
| Yellow        |             50% |
| Red           |             75% |
| Purple        |            100% |

### 6.2 Recovery Formula

Recovery is calculated as a percentage of the missing energy, not as a percentage of maximum capacity.

$[
E_{new}=E_{current}+p(E_{max}-E_{current})
]$

Where:

- $E_{current}$: Current energy.
- $E_{max}$: Maximum energy capacity.
- $p$: Crystal recovery percentage.
- $E_{new}$: Energy after recovery.

The result must never exceed maximum capacity.

### 6.3 Recovery Examples

Assuming a maximum capacity of 100 units:

| Current Energy | Green (+10%) | Blue (+25%) | Purple (+100%) |
| -------------: | -----------: | ----------: | -------------: |
|             80 |           82 |          85 |            100 |
|             50 |           55 |        62.5 |            100 |
|             20 |           28 |          40 |            100 |
|              0 |           10 |          25 |            100 |

### 6.4 Crystal Consumption Rules

A crystal can be collected whenever:

$currentEnergy < maxEnergy$

This condition is strict.

Even a small amount of missing energy permits collection. For example, a lantern at 99.9% can still be recharged.

When energy is already at maximum capacity:

- The crystal cannot be collected.
- The crystal must not be consumed.
- Its availability must remain unchanged.

Each crystal can only be used once.

After successful collection, the crystal must disappear or display a depleted visual state.

Crystals can be collected even when lantern energy is zero.

## 7. Recharge Crystal Visual Behavior

Crystals must remain visually recognizable independently of the lantern's functional illumination.

### 7.1 Self-Emission

Each crystal has a minimum visual emission and a visual halo.

This allows crystals to remain recognizable in darkness, including when the lantern is completely depleted.

### 7.2 Dynamic Brightness

Crystal brightness increases according to the actual functional illumination received at the crystal's world position.

Brightness decreases as received illumination decreases.

This behavior must account for the lantern's distance and light falloff.

Crystal brightness must not be determined solely by the lantern's remaining energy percentage.

### 7.3 Functional Lighting Separation

Crystal emission and halos are purely visual.

They must not:

- Illuminate the ground.
- Illuminate surrounding tiles or objects.
- Contribute to functional lighting calculations.
- Reveal switches or other interactive objects.

Environmental illumination from crystals may be considered in a future prototype, but it is explicitly outside the scope of Prototype 0.0.8.

### 7.4 Camera Visibility

Crystals must only be rendered when they are within the camera's visible area.

Their visibility must be determined using the actual camera bounds rather than assumptions based on the current room dimensions or sprite sizes.

This supports future levels with larger environments and larger visual assets.

## 8. Level Configuration

Each level must be able to define its own resource distribution.

At minimum, level configuration must support:

- Initial lantern energy.
- Recharge crystal placement.
- Recharge crystal color.

The following values remain global initially:

- Maximum lantern capacity.
- Energy consumption rate.
- Low-energy threshold.
- Functional lighting intensity curve.

This approach keeps the lantern's behavior consistent while allowing individual levels to establish different resource challenges.

Levels may vary in length, complexity, initial energy, and available recharge sources.

The system must not assume a universal level duration or automatically change the global consumption rate based on level length.

> **Scope of Prototype 0.0.8:** level-specific initial energy and crystal placement are deferred to a later milestone and are not implemented. Prototype 0.0.8 uses the default initial energy of 100 units and a single fixed room (see Section 18.4).

## 9. Initial Balance Parameters

The following values are approved as the initial configuration for Prototype 0.0.8.

They are starting points for implementation and playtesting, not final balance commitments.

| Parameter               |        Initial Value | Status                    |
| ----------------------- | -------------------: | ------------------------- |
| Maximum Energy          |            100 units | Design baseline           |
| Initial Energy          | 100 units by default | Per level: deferred (§8) |
| Energy Consumption Rate |    0.20 units/second | Provisional               |
| Low Energy Threshold    |                  20% | Approved initial value    |
| Illumination Radius     |             Constant | Design decision           |
| Lighting Curve          |         Conservative | Approved initial behavior |
| Energy at Depletion     |              0 units | Design decision           |

At a consumption rate of 0.20 units per second, a fully charged lantern takes approximately 500 seconds (8 minutes and 20 seconds) to deplete without recharge.

This duration is a reference for initial balance testing, not a required level duration.

### 9.1 Initial Lighting Curve

| Energy | Intensity |
| -----: | --------: |
|   100% |      100% |
|    75% |       97% |
|    50% |       90% |
|    25% |       65% |
|    10% |       35% |
|     5% |       20% |
|     0% |        0% |

These values must remain easy to adjust during playtesting.

## 10. Future Considerations

The following ideas are acknowledged but are not part of Prototype 0.0.8:

- Inventory-based item management.
- Reusable recharge stations with specific requirements.
- Limited energy reserve zones.
- Environmental illumination emitted by recharge crystals.
- Additional crystal types or special recharge mechanics.
- More advanced level-specific resource configurations.

Future inventory functionality must pause gameplay and stop energy consumption while open.

These features must not introduce unnecessary abstractions into the current implementation.

## 11. Design and Implementation Principles

The implementation must follow the existing architecture and project guidelines.

- Reuse the existing `InteractiveObject` abstraction for recharge crystals.
- Reuse `InteractionSystem` for player interaction.
- Keep the lantern energy model independent from rendering.
- Keep functional lighting calculations separate from purely visual effects.
- Avoid introducing a generic resource manager or inventory system.
- Avoid unnecessary event systems, ECS, or other premature abstractions.
- Keep balance parameters easy to modify.
- Preserve frame-rate-independent behavior.
- Maintain consistency between rendered lighting and analytical lighting queries.

The implementation should evolve with the prototype rather than attempting to anticipate the architecture of the entire game.

## 12. Implementation Status — FL-02

This section records what FL-02 — Implement Lantern Energy System delivered. It does not change the approved design in Sections 1 to 11, which remain the reference for all lantern behavior.

### 12.1 Approved Design Rules Covered by FL-02

FL-02 addresses the following approved rules:

| Rule                                                               | Section |
| ------------------------------------------------------------------ | ------- |
| Energy invariant `0 ≤ currentEnergy ≤ maxEnergy`                   | 2.1     |
| `reset()` restores the lantern's initial energy                    | 2.2     |
| Frame-rate-independent continuous consumption                      | 3.1     |
| Consumption independent of player movement                         | 3       |
| Consumption disabled while paused                                  | 3.2     |
| Energy clamped at zero on depletion                                | 3.3     |
| Low-energy and depleted states, mutually exclusive                 | 5       |
| Recovery as a fraction of the missing energy                       | 6.2     |
| Recovery allowed while `currentEnergy < maxEnergy` (strict)        | 6.4     |
| Global maximum energy, consumption rate and low-energy threshold   | 8, 9    |

The Section 2.2 rule that initial energy is restored when a level restarts was only partially covered by FL-02: `Lantern::reset()` restored the initial energy, but the game had no level restart. FL-08 completes it by calling `reset()` from the room restart (see Section 13).

### 12.2 Implemented Behavior

The energy model is implemented by the `Lantern` class (`src/game/Lantern.h`, `src/game/Lantern.cpp`). It does not depend on SDL, `Game`, `LightingSystem` or `InteractionSystem`.

| Parameter               |     Implemented Value |
| ----------------------- | --------------------: |
| Maximum Energy          |             100 units |
| Initial Energy          |             100 units |
| Energy Consumption Rate |     0.20 units/second |
| Low Energy Threshold    | 20% of maximum energy |

The values are constants in `Lantern.h`, so they remain easy to adjust during playtesting.

Implemented behavior:

- `update(deltaTime)` applies the consumption formula from Section 3.1. Non-positive delta times are ignored, and a depleted lantern stays at zero.
- `recharge(recoveryFraction)` applies the recovery formula from Section 6.2. Fractions outside `[0, 1]` are ignored, and nothing happens when energy is already at maximum.
- `reset()` restores the current energy to the lantern's initial energy.
- `isLowEnergy()` is true when energy is at or below 20% of the maximum and above zero.
- `isDepleted()` is true when energy is zero.
- `getEnergyPercentage()` returns the current energy as a fraction of the maximum, between 0 and 1.

`Game` owns one `Lantern` and calls `update(deltaTime)` every frame while gameplay is active, whether or not the player moves.

A minimal pause is available through the `P` key:

- `P` toggles between paused and active. Repeated key events from a held key are ignored.
- While paused, energy consumption, player movement, interactions, mechanisms and timers stop.
- Rendering and event processing continue, so the window can still be closed.
- Delta time keeps being measured while paused, so resuming never drains the time spent paused.

### 12.3 Implementation Refinement: Recharge Rounding

During FL-02, a rounding rule was added on top of the recovery formula in Section 6.2. A recharge is applied in this order:

1. The recovered energy is calculated with the formula from Section 6.2.
2. The result is rounded up to the next tenth of a unit. A result that already is an exact tenth is kept unchanged.
3. The rounded result is limited to the maximum energy, so it never exceeds it.

| Formula Result | Stored Energy |
| -------------: | ------------: |
|           99.0 |          99.0 |
|          99.01 |          99.1 |
|           99.1 |          99.1 |
|          99.11 |          99.2 |
|          99.91 |         100.0 |

All recovery examples in Section 6.3 already produce exact tenths, so they are unaffected. A lantern at 99.9 can still be recharged, as Section 6.4 requires; a 25% recovery from 99.9 now stores 100 instead of 99.925.

The rounding applies only to recharges. Continuous consumption is not rounded.

### 12.4 Reserved for FL-03 and Later

The following approved rules are not implemented yet. The energy-dependent illumination originally listed here was delivered by FL-03 (see Section 14), and the residual player glow, HUD and low-energy warning by FL-06 (see Section 17).

- Level-specific initial energy and crystal placement (Sections 2.2 and 8). The lantern currently always starts with the default initial energy.
- Main menu, loading screen and inventory states (Section 3.2). Only active gameplay, the minimal pause and the restart confirmation exist.

## 13. Implementation Status — FL-08

This section records what FL-08 — Implement Room Restart delivered. It completes the Section 2.2 rule that initial energy is restored when a level restarts. Since the prototype has a single room, restarting the level means restarting that room.

### 13.1 Implemented Behavior

- `R` opens a restart confirmation. The window title shows `Restart room? Enter: confirm | Esc: cancel` while it is open, and returns to `Fairy Lights` when it closes.
- The confirmation can be opened while the game is paused.
- While it is open, only `Enter` and `Esc` are handled. Movement, interactions and the pause toggle are ignored, and gameplay updates, including energy consumption, are skipped, as Section 3.2 requires for non-gameplay states. Closing the window still works.
- `Enter` restarts the room and leaves the game unpaused. `Esc` closes the confirmation without changing any gameplay state, keeping the pause state from before it was opened.
- Repeated key events from held keys are ignored, as with `P` and `E`.
- Delta time keeps being measured while the confirmation is open, so closing it never drains the time spent in it.
- The frame in which the confirmation is confirmed or cancelled runs no gameplay update. A restart is never followed by energy consumption or movement in that same frame, and cancelling never changes gameplay state. Any other key pressed in that same frame after `Enter` or `Esc` is ignored, so it cannot pause, interact or reopen the confirmation; closing the window still works. Gameplay resumes on the next frame.

The restart restores, in place:

| State                     | Restored To                                       |
| ------------------------- | ------------------------------------------------- |
| Player position           | Starting position of the room                     |
| Lantern energy            | Initial energy, through `Lantern::reset()`        |
| Switch                    | `Inactive`, through `Switch::reset()`             |
| Exit                      | `Locked`, not escaped, no pending locked attempt  |
| Locked-exit feedback      | Cleared                                           |
| Pause                     | Not paused                                        |

The lighting is updated as part of the restart, so the first frame afterwards already shows the light at the starting position. The room objects stay registered in the `InteractionSystem`, so `Game`'s pointers to them remain valid.

### 13.2 Not Covered

- Recharge crystals did not exist yet when FL-08 was delivered. FL-04 added them to the restart (see Section 15).
- Level-specific initial energy (Sections 2.2 and 8) is still not implemented; the restart restores the lantern's default initial energy.

## 14. Implementation Status — FL-03

This section records what FL-03 — Integrate Energy with Lighting System delivered. It implements Sections 4, 4.1 and 4.2, and the loss of functional illumination on depletion from Section 3.3.

### 14.1 Energy-to-Intensity Curve

`Lantern::getIntensity()` converts the normalized energy into a light intensity multiplier in `[0, 1]`, using the control points of Sections 4.1 and 9.1.

Intermediate values are interpolated with a monotone piecewise cubic Hermite interpolation (PCHIP, Fritsch–Carlson):

- Inner tangents are the weighted harmonic mean of the slopes of the neighbouring segments.
- End tangents use the one-sided three-point estimate with the Fritsch–Carlson corrections, so the end segments stay monotone.
- The curve passes exactly through every control point, never decreases, never overshoots the control points, and has no slope jumps at them.
- A depleted lantern returns exactly 0 and a full lantern exactly 1. An undefined energy value is treated as 0.

| Remaining Energy | Intensity |
| ---------------: | --------: |
|             100% |    1.0000 |
|              90% |    0.9920 |
|              60% |    0.9364 |
|              35% |    0.7769 |
|              20% |    0.5693 |
|              15% |    0.4677 |
|             7.5% |    0.2809 |
|               1% |    0.0441 |

The control points are constants in `Lantern.cpp` and the tangents are derived from them, so the curve remains easy to adjust during playtesting.

### 14.2 Effective Intensity

`Game` passes the lantern's intensity to `LightingSystem::update()` every active frame, after the lantern drains, together with the light position. The lighting system does not know about energy or the lantern: it only limits the multiplier to `[0, 1]`, treating an undefined value as 0.

The effective intensity at a position is the source intensity multiplied by the existing spatial falloff. A single function computes it, and both the darkness overlay and the analytical queries use it:

- The overlay alpha at each pixel is `(1 − effective intensity) × 220`.
- Object visibility and interaction requirements are checked against the same effective intensity.

The light radius (160 pixels), the spatial falloff, the maximum darkness alpha (220) and the visibility and interaction thresholds are unchanged. At full energy the overlay matches the previous one, apart from at most one alpha step of rounding on isolated pixels.

When the lantern is depleted, the effective intensity is exactly 0 everywhere and the overlay is a uniform darkness of alpha 220. The player is still drawn above the overlay, can keep moving, and can use the exit, which requires no light. The switch can neither be seen nor used.

The lighting is updated at startup, every active frame, and on a room restart, so it always reflects the current energy. While paused or while the restart confirmation is open, the intensity does not change.

### 14.3 Gameplay Note

From the player's starting position, the switch can be used while the lantern has more than about 7.6% energy and seen while it has more than about 4.2%. When FL-03 was delivered there were no recharge crystals, so a lantern that ran low before the switch was activated left the room unsolvable, and the room restart from FL-08 was the only recovery path. FL-04 adds a recharge crystal to the room (see Section 15).

### 14.4 Not Covered

- Residual player glow (Section 4.3), delivered by FL-06 (see Section 17).
- HUD and low-energy warning (Section 5), delivered by FL-06 (see Section 17).
- Recharge crystal emission and halo (Section 7). Crystals themselves were delivered by FL-04 (see Section 15), and their visual behavior by FL-05 (see Section 16).

## 15. Implementation Status — FL-04

This section records what FL-04 — Implement Recharge Crystals delivered. It implements Section 6 and reuses the `InteractiveObject` abstraction, as Section 11 recommends.

### 15.1 Implemented Behavior

`RechargeCrystal` (`src/game/objects/RechargeCrystal.h`, `src/game/objects/RechargeCrystal.cpp`) implements the five crystal types of Section 6.1:

| Type     | Recovery of Missing Energy |
| -------- | -------------------------: |
| `Green`  |                        10% |
| `Blue`   |                        25% |
| `Yellow` |                        50% |
| `Red`    |                        75% |
| `Purple` |                       100% |

- The player collects a crystal by pressing `E` within interaction range. It never recharges the lantern automatically.
- The recovery uses `Lantern::recharge()`, so it follows the formula of Section 6.2 and the rounding of Section 12.3, and never exceeds the maximum energy. The examples of Section 6.3 are reproduced exactly.
- A crystal can be collected only while `currentEnergy < maxEnergy`, a strict condition (Section 6.4). With a full lantern it is not consumed, its availability does not change, and it does not prevent the player from using a nearby object.
- It can be collected when energy is zero, and its collection does not depend on the light it receives.
- Each crystal can be collected once. After collection it disappears.
- The lighting is updated as soon as the lantern is recharged.
- While the game is paused or the restart confirmation is open, crystals cannot be collected.
- A room restart makes every crystal available again.

The crystal does not depend on SDL, `Game`, `Lantern` or `LightingSystem`. `Game` reports whether the lantern is missing energy before each interaction, and applies the recharge when the crystal reports its collection.

### 15.2 Room Configuration

The current room contains one `Blue` crystal at world position `(1.5, 1.5)`, away from the player's starting position, the switch and the exit.

### 15.3 Temporary Representation

When FL-04 was delivered, a crystal was drawn as a simple diamond in its color, above the darkness overlay, so it stayed visible even when the lantern was depleted. It had no emission, halo or dynamic brightness. FL-05 replaced this representation (see Section 16).

### 15.4 Not Covered

- Crystal self-emission, halo, dynamic brightness and camera-based visibility (Section 7), delivered by FL-05 (see Section 16).
- Level-specific crystal placement and color (Section 8). The crystal is part of the current room's fixed layout.

## 16. Implementation Status — FL-05

This section records what FL-05 — Crystal Visual Behavior delivered. It implements Section 7 using SDL2 primitives only, without textures or other graphic assets.

### 16.1 Self-Emission and Dynamic Brightness

Each frame, `Game` reads the functional light received at the crystal's world position with the same query used for visibility and interaction (Section 14.2). That value already accounts for the lantern's energy, distance and falloff, so the brightness is never derived from the energy percentage alone (Section 7.2).

```text
brightness = 0.4 + 0.6 * received
```

- The crystal's color channels are multiplied by `brightness`. Its alpha is unchanged.
- With no light, including a depleted lantern, a crystal keeps 40% of its brightness and stays recognizable (Section 7.1).
- With full light it shows its original color.
- Each of the five types keeps its own color at every brightness.

### 16.2 Halo

- The halo is a soft disc with a fixed radius of 24 pixels around the crystal's center, drawn with `SDL_RenderGeometry` as a fan of 24 triangles.
- Its center uses the crystal's color with an alpha from 70, in darkness, to 180, at full light, interpolated with the received light. Its outer edge is fully transparent.
- It is drawn with alpha blending just before the crystal's diamond. The renderer's previous blend mode is read before drawing and restored afterwards, whatever it was, also when drawing the halo fails.
- If drawing the halo fails, the diamond is still drawn. The failure is not logged, since it would repeat every frame.
- `SDL_RenderGeometry` requires SDL 2.0.18 or newer, which the build now requires.

### 16.3 Functional Lighting Separation

The crystal and its halo are drawn above the darkness overlay and only change pixels inside the halo's area. They do not modify the lighting mask, light queries, object visibility or interaction rules, as Section 7.3 requires.

### 16.4 Visible Area

The game has no camera yet, so the renderer's current viewport is the visible area (Section 7.4). A crystal is skipped only when its halo's full rectangle lies completely outside the viewport. A partially visible crystal is drawn, and SDL clips the rest. Collected crystals are not drawn and reappear when the room restarts.

### 16.5 Not Covered

- Ambient or environmental lighting from crystals (Section 7.3).
- Particles, animations or pulsing effects.
- A camera or a general culling system.
- Final crystal artwork. The diamond and halo remain SDL2 primitives.

## 17. Implementation Status — FL-06

This section records what FL-06 — HUD & Depleted State delivered. It implements the HUD and low-energy warning of Section 5 and the residual player glow of Section 4.3, using SDL2 primitives only, without fonts, textures or new dependencies.

### 17.1 Energy HUD

- A horizontal bar of 200 × 14 pixels in the top-left corner of the window, 16 pixels from each edge, drawn above everything else, so it is always visible, including when the lantern is depleted, while paused and while the restart confirmation is open.
- An opaque dark background and a one-pixel border keep it readable at every darkness level.
- The fill is proportional to `Lantern::getEnergyPercentage()`. Its width is rounded up, so any energy above zero shows at least one pixel, and the bar is completely empty only when the energy is exactly zero.
- A vertical mark, extending slightly above and below the bar, shows the low-energy threshold. Its position comes from `Lantern::LOW_ENERGY_THRESHOLD`.
- The bar shows no numbers.

The HUD reads the lantern's state every time it is drawn and keeps no copy of it, so it updates continuously as energy drains, after a recharge and after a room restart, as Section 5 requires. While the game is paused or the restart confirmation is open the energy does not change, so neither does the HUD.

### 17.2 Low-Energy Warning

The three states of Section 5 come directly from `Lantern::isLowEnergy()` and `Lantern::isDepleted()`; the HUD never recalculates them.

| State      | Fill                | Border    | `!` Indicator |
| ---------- | ------------------- | --------- | ------------- |
| Normal     | Warm light yellow   | Light     | Hidden        |
| Low Energy | Orange              | Red       | Shown         |
| Depleted   | None (empty bar)    | Dim red   | Hidden        |

- The `!` indicator is drawn to the right of the bar with two filled rectangles, a stem and a dot, in the same red as the border. It gives the warning a shape as well as a color.
- The warning is static: no animation, blinking, pulsing or timers. It appears and disappears in the same frame the lantern's state changes.
- At exactly 20% energy the warning is shown, since Low Energy includes the threshold.

### 17.3 Residual Player Glow

- While `Lantern::isDepleted()` is true, a soft warm glow (RGB 255, 200, 120) is drawn on the floor, centered at the player's feet.
- It is a flattened ellipse with radii of 22 × 11 pixels, matching the isometric floor, fading from an opacity of 90 at its center to fully transparent at its edge.
- It is drawn above the darkness overlay and below the crystals and the player, so the player always stays on top of it.
- It disappears in the same frame the lantern is recharged or the room restarts.

The glow is purely visual, as Section 4.3 requires. It is drawn only while rendering and never reaches the `LightingSystem`: the darkness overlay, the light queries, object visibility and interaction requirements are unchanged. With a depleted lantern, every light query still returns 0, the switch stays hidden and unusable, and the exit, which needs no light, can still be used.

### 17.4 Radial Glow Rendering

The FL-05 crystal halo was generalized into a single radial glow drawing function with separate horizontal and vertical radii, used by both the crystal halos and the residual glow. It keeps the behavior of Section 16.2:

- A fan of 24 triangles drawn with `SDL_RenderGeometry`, with the color fading from the center alpha to fully transparent at the edge.
- The renderer's blend mode is read and alpha blending is set before drawing. If either fails, the glow is skipped and the blend mode is left unchanged. Otherwise the previous blend mode is always restored, even if `SDL_RenderGeometry` fails.
- A skipped glow never prevents drawing the crystal, the player or the HUD, and the failure is not logged, since it would repeat every frame.

The crystal halos are rendered exactly as before: their radius, colors, alpha and brightness are unchanged.

### 17.5 Not Covered

- Numeric energy display. It would require a font or a custom digit renderer.
- Animated or audio warnings.
- Level-specific initial energy and crystal placement (Sections 2.2 and 8).

## 18. Implementation Status — FL-07

This section records what FL-07 — Testing, Quality & CI delivered. It does not change any approved rule: energy, lighting, interaction and recharge behave as described in Sections 12 to 17.

### 18.1 Automated Tests

- Unit tests cover `Lantern`, `LightingSystem`, `InteractionSystem` and the interactive objects through their public APIs.
- Integration tests drive the real `Game` frame by frame, with SDL's dummy video driver, the software renderer, simulated events and a fixed frame time, and check what the player sees: the HUD, the lighting, the objects and the room's outcome.
- The lantern keeps its energy in double precision, so continuous drain gives the same result at any frame rate (Section 3.1), while its public API still uses `float`.

### 18.2 Automatic Pause

Section 3.2 requires consumption to stop whenever gameplay is not active. Besides the manual pause (`P`), the game now pauses automatically while its window is inactive:

| Window event                     | Effect                                  |
| -------------------------------- | --------------------------------------- |
| Focus lost                       | Automatic pause (focus reason)          |
| Minimized                        | Automatic pause (minimized reason)      |
| Focus gained                     | Clears the focus reason only            |
| Restored, or maximized           | Clears the minimized reason only        |

- The two reasons are tracked separately, so regaining the focus never resumes a minimized window, whatever the order of the events.
- The automatic pause is independent of the manual pause. Ending it never resumes a game paused with `P`.
- While either pause is active, energy consumption, movement, interactions, mechanisms and timers stop.
- The restart confirmation works during an automatic pause. A restart clears only the manual pause, since the automatic pause follows the window state.
- Repeated window events have no further effect.
- Any frame in which the automatic pause was active, including the one that ends it, skips its gameplay update. The time the window spent inactive, which that frame's time may include, is never drained. No limit is applied to the frame time.

### 18.3 Continuous Integration

Every push and pull request to `main` checks the formatting of all C++ sources and tests, and builds and runs every test in Release with debug logs both disabled and enabled.

### 18.4 Scope of Prototype 0.0.8

Prototype 0.0.8 covers the energy system, the energy-dependent lighting, recharge crystals, the energy HUD, the depleted state and their integration in a single fixed room.

Level-specific initial energy and crystal placement (Sections 2.2 and 8) are outside the scope of Prototype 0.0.8 and are reserved for a later milestone. The approved rules in those sections remain the design target, but the current implementation does not provide them: the lantern always starts with the default initial energy, and the room has one `Blue` crystal at a fixed position (Section 15.2).

## 19. Validation Status — FL-07.4

This section records the validation state of Prototype 0.0.8. It does not change any approved rule.

| Kind                    | Status                                                                              |
| ----------------------- | ----------------------------------------------------------------------------------- |
| Automated tests         | 98 cases (63 unit, 35 integration), passing locally with debug logs disabled and enabled (Section 18.1). |
| Continuous integration  | Passed in GitHub Actions for commit `a94bad4`: formatting, and Release build and tests with debug logs disabled and enabled (Section 18.3). |
| Manual validation       | Completed: 12/12 manual tests PASS.                                                 |

The [manual validation checklist](../testing/manual-validation.md) describes the manual tests, organized by area, with their setup, steps, expected results and pass criteria, and records their results. It also lists the behaviors that are covered only by automated tests. All 12 manual tests were executed and passed; their observations are recorded there.

The initial balance values (Section 9) remain pending playtesting; the manual validation checks that the implementation behaves as designed, not whether the balance is final.

---

**Document Status:** Approved design. Prototype 0.0.8 completed.\
**Next Milestones:** Level-specific initial energy and crystal placement, after Prototype 0.0.8 (see Section 18.4).

**Implementation Status:** FL-02 — Implement Lantern Energy System implemented (see Section 12). FL-08 — Implement Room Restart implemented (see Section 13). FL-03 — Integrate Energy with Lighting System implemented (see Section 14). FL-04 — Implement Recharge Crystals implemented (see Section 15). FL-05 — Crystal Visual Behavior implemented (see Section 16). FL-06 — HUD & Depleted State implemented (see Section 17). FL-07 — Testing, Quality & CI implemented (see Section 18). FL-07.4 — Manual validation completed, 12/12 manual tests passed (see Section 19). FL-07 and Prototype 0.0.8 completed.

---

<div align="center" style="font-size: 10px;">
  <i>@mArtavia.Dev - Mauricio Artavia Monge</i>
</div>
