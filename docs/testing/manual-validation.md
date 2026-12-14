# Manual Validation — Prototype 0.0.8

**Project:** Fairy Lights\
**Prototype:** 0.0.8 — Light & Resource Management\
**Task:** FL-07.4 — Manual validation and milestone documentation\
**Status:** Completed — 12/12 manual tests passed

---

## 1. Purpose

This checklist validates Prototype 0.0.8 by playing the real game in a real window. It complements the automated tests: it focuses on what they cannot judge, such as how the game looks and feels, the real keyboard, and the window manager's focus and minimize events.

The approved rules are described in the [Lantern Energy System](../design/lantern-energy.md) design document. This checklist does not change them; when a result differs from it, the test fails and the difference is recorded in its notes.

## 2. Validation Status

| Kind                     | Status                                                                                                   |
| ------------------------ | -------------------------------------------------------------------------------------------------------- |
| Automated tests (CTest)  | Passing locally with debug logs disabled and enabled: 63 unit and 35 integration test cases.             |
| Continuous integration   | Passed in GitHub Actions for commit `a94bad4`: formatting, and Release build and CTest with debug logs disabled and enabled. |
| Manual tests             | Completed: 12/12 passed. Results are recorded in [Section 8](#8-results).                                |

A manual test is marked `PASS` or `FAIL` only after it has been executed by a person. It passes when its pass criterion is met; any deviation from its steps observed during the execution is recorded in its notes in [Section 8](#8-results). The 98 automated test cases and the 12 manual tests are counted separately.

## 3. What the Automated Tests Already Cover

The integration tests (`tests/GameIntegrationTests.cpp`) drive the real game frame by frame with SDL's dummy video driver, simulated events and a fixed frame time. They already check, through the rendered pixels and the window title:

- Energy drain, the HUD width, the low-energy warning and the depleted state.
- Manual pause and restart confirmation, including keys pressed in the same frame as `Enter` or `Esc`.
- The automatic pause, with these window event sequences:
  - Focus lost, or minimized, stops drain, movement and interaction.
  - Focus lost then gained, minimized then restored, and minimized then maximized resume play, and the resuming frame consumes no time.
  - Focus gained or restored while paused with `P` keeps the manual pause, also when `P` was pressed while the window was inactive.
  - The restart confirmation opens, stays open across focus changes, and confirms or cancels while the window has no focus or is minimized.
  - Focus lost and minimized, each repeated, in one frame; focus gained, even twice, while still minimized; restored then minimized again in one frame; restored twice; focus gained and restored while already active.
  - Focus lost and gained in one frame consumes no time, and an `E` after them in that frame does not interact.

  Other orders and other window events, such as hidden or shown, are not tested.
- Switch, exit and crystal rules, including light requirements in dim light and in darkness.
- Restart of every room element, and the complete room.

The unit tests cover the lantern's formulas, the lighting curve, interaction selection and each object's rules, such as a crystal not being consumed while the lantern is full.

The manual tests therefore do not repeat exact values or event combinations. They check what a person sees and does: whether the scene is readable, whether the light, HUD and glows look as intended, whether the real keyboard and window manager behave as the simulated events do, and whether the room is playable from start to end.

## 4. Environment

### 4.1 Reference Environment

The checklist was prepared for the development environment below. Record the actual environment with each result.

| Item              | Value                                      |
| ----------------- | ------------------------------------------ |
| Operating system  | Ubuntu with GNOME on X11                   |
| SDL               | 2.30.0                                     |
| CMake             | 3.28.3                                     |

### 4.2 Builds

Both builds are Release builds, using the same directories as the CI workflow. They are ignored by Git.

```bash
# Debug logs disabled
cmake -S . -B build-logs-off -DCMAKE_BUILD_TYPE=Release -DFAIRY_LIGHTS_DEBUG_LOGS=OFF
cmake --build build-logs-off

# Debug logs enabled
cmake -S . -B build-logs-on -DCMAKE_BUILD_TYPE=Release -DFAIRY_LIGHTS_DEBUG_LOGS=ON
cmake --build build-logs-on
```

Before the manual tests, confirm the automated tests pass on the same working tree:

```bash
ctest --test-dir build-logs-off --output-on-failure
ctest --test-dir build-logs-on --output-on-failure
```

### 4.3 Running the Game

Run the game from a terminal placed next to the game window, so both are visible:

```bash
./build-logs-on/FairyLights     # sessions that require logs
./build-logs-off/FairyLights    # sessions without logs
echo $?                         # exit code, after the game closes
```

Debug logs are written to the standard error stream and player messages (`The exit is locked.`, `You escaped the room!`) to the standard output, so both appear in the terminal. Do not pipe the game's output if the exit code has to be checked.

To keep a copy of the logs, redirect them to a file outside the repository, for example `./build-logs-on/FairyLights 2> ~/fairy-lights-manual.log`, and follow it with `tail -f` in a second terminal.

### 4.4 Tools

- A stopwatch, for the tests that measure time.
- Optionally, a screenshot tool, to attach evidence to failed tests.

## 5. Reference Data

### 5.1 Energy Timeline

The lantern drains 0.20 units per second of active play, from 100 units. With logs enabled, a `[DEBUG] [Lantern] Energy level N%: …` line is written each time the energy reaches a multiple of 5%, every 25 seconds of active play. These lines are the clock of the long tests.

| Active time | Energy | Event                                                                 |
| ----------: | -----: | --------------------------------------------------------------------- |
|        25 s |    95% | First `Energy level` log                                              |
|       400 s |    20% | `Energy level 20%` and `Low energy` logs; low-energy warning appears  |
|       450 s |    10% | `Energy level 10%` log                                                |
|      ≈462 s |  ≈7.6% | Switch no longer usable from the player's starting position           |
|       475 s |     5% | `Energy level 5%` log                                                 |
|      ≈479 s |  ≈4.2% | Switch no longer visible from the player's starting position          |
|       500 s |     0% | `Energy level 0%` and `Depleted.` logs                                |

Times only count active play: time spent paused, in the restart confirmation, or with the window inactive is not counted.

### 5.2 Room Landmarks

| Element             | Location and appearance                                                                                     |
| ------------------- | ----------------------------------------------------------------------------------------------------------- |
| Window              | 800 × 600, titled `Fairy Lights`                                                                            |
| Energy HUD          | Top-left corner: a bar with a dark background, a border and a vertical low-energy mark at 20%               |
| Player              | White rectangle, starting near the center of the room                                                       |
| Switch              | Just left of the player's starting position. Dark grey-blue lever while inactive, yellow while active       |
| Exit                | On the right-hand wall. Red while locked, green while unlocked, briefly white after a locked attempt        |
| Recharge crystal    | Blue diamond with a soft halo, near the room's far (top) corner                                             |

### 5.3 Movement Recipes

The player moves at 2.5 tiles per second and stops at the room's boundaries, so holding a key until the player stops reaches a reproducible position:

| Recipe          | From                | Keys                                              | Result                                  |
| --------------- | ------------------- | ------------------------------------------------- | --------------------------------------- |
| To the exit     | Starting position   | Hold `D` until the player stops (about 1 s)       | In front of the exit, within range      |
| To the crystal  | Anywhere            | Hold `A` until the player stops, then hold `W` until the player stops | Corner next to the crystal, within range |
| Far corner      | Anywhere            | Hold `D` and `W` together until the player stops  | Right-hand far corner; the switch and the crystal are out of the light |

From the starting position, `E` reaches the switch and nothing else.

## 6. Sessions

The tests are grouped into sessions, so that one run of the game covers several tests and the long drain is only played once. Run the sessions in this order; each one starts a new game.

| Session | Tests                                      | Build          | Approximate duration |
| ------- | ------------------------------------------ | -------------- | -------------------: |
| S1      | MV-01, MV-11, MV-12                        | Logs OFF       |                3 min |
| S2      | MV-04, MV-05, MV-06                        | Logs ON        |                6 min |
| S3      | MV-07, MV-08                               | Logs ON        |                4 min |
| S4      | MV-02, MV-03, MV-09, MV-10                 | Logs ON        |               10 min |

## 7. Checklist

Each test lists its goal, setup, exact steps, expected result, pass criterion, and whether it requires debug logs. Expected log lines are given without the `[DEBUG]` prefix where it is obvious.

### 7.1 Startup and Initial Room State

#### MV-01 — Initial room state

- **Goal:** The game starts in a clean, readable initial state.
- **Requires logs:** No. Run with logs OFF; optionally repeat step 1 with logs ON.
- **Setup:** Build `build-logs-off`. Terminal next to the game window.
- **Steps:**
  1. Run `./build-logs-off/FairyLights`.
  2. Without pressing any key, look at the window for 5 seconds.
  3. Look at the terminal.
- **Expected result:**
  - An 800 × 600 window titled `Fairy Lights` opens, showing the isometric room with its walls and floor.
  - The player is near the center, surrounded by a smooth circle of light; the rest of the room is dark.
  - The switch is visible next to the player, with its dark (inactive) lever. The exit is visible and red.
  - The blue crystal and its halo are visible near the far corner.
  - The HUD bar is full, in a warm light yellow, with a light border, the low-energy mark visible, and no `!`.
  - With logs OFF, the terminal shows nothing. With logs ON, it shows `[Lighting] Initialized: …` and `[Game] Initialized: window 800x600, energy 100.0/100.0.`
- **Pass criterion:** Every expected item is observed; nothing flickers, is misplaced or is missing.

### 7.2 Progressive Energy Drain

#### MV-02 — Energy drain over time and dimming light

- **Goal:** Energy drains steadily during play, whether or not the player moves, and the light fades as the design curve describes, without changing its radius.
- **Requires logs:** Yes (as a clock).
- **Setup:** Session S4, step 1. `./build-logs-on/FairyLights`, stopwatch started when the window opens.
- **Steps:**
  1. **Drain while moving:** walk around the room with `WASD` without stopping, until the `Energy level 95%` log. Do not press `E`. Note the stopwatch time.
  2. **Back to the starting position:** press `R`, then `Enter`. Restart the stopwatch at `Enter`.
  3. **Drain while standing still:** from now on, do not touch the keyboard until MV-09 asks for it. Note the stopwatch time of each `Energy level` log.
  4. Watch the light around the player until the `Energy level 20%` log (400 s).
- **Expected result:**
  - Step 1: the `Energy level 95%` log appears about 25 seconds after the start, although the player is moving. The light follows the player smoothly, with no visible seams or jumps.
  - Step 2: the restart puts the player back at the exact starting position, with full energy and the switch inactive. The log shows `Room restarted: player (4.0, 3.0), energy 100.0.` From there, the switch is within interaction range (0.71 tiles away, for a range of 0.85), so MV-03 and MV-09 continue from this position without moving.
  - Step 3: `Energy level` logs appear about every 25 seconds while standing still: `95%` at about 25 s, `50%` at about 250 s.
  - The light barely changes during the first half of the charge, and becomes noticeably dimmer below about 25% energy. Its radius stays the same.
- **Pass criterion:** Each log arrives within ±5 s of its expected time, and the light dims gradually without flickering or sudden jumps.

### 7.3 HUD and Low-Energy Threshold

#### MV-03 — HUD drain and low-energy warning

- **Goal:** The HUD follows the energy continuously and shows the low-energy warning at the threshold.
- **Requires logs:** Yes.
- **Setup:** Continues S4 after MV-02, standing still at the starting position since its restart.
- **Steps:**
  1. During the drain, watch the HUD bar.
  2. When the `Energy level 20%` log appears, look at the HUD.
  3. Watch the HUD for 10 more seconds.
- **Expected result:**
  - The bar shrinks gradually, about one pixel every 2.5 seconds, never jumping.
  - At the `Energy level 20%` and `Low energy: 20.0 (20.0%).` logs, the bar's end reaches the low-energy mark, the fill turns orange, the border turns red, and a red `!` appears to the right of the bar.
  - The warning is static: it does not blink or pulse.
  - The HUD stays readable over the darkness.
- **Pass criterion:** The warning appears together with the `Low energy` log, and is static and readable.

### 7.4 Manual Pause and Resume

#### MV-04 — Manual pause with `P`

- **Goal:** `P` freezes gameplay and resumes it without consuming the paused time.
- **Requires logs:** Yes (as a clock); the HUD check works without logs.
- **Setup:** Session S2. `./build-logs-on/FairyLights`, stopwatch ready.
- **Steps:**
  1. Within the first 5 seconds, hold `D` and press `P` while holding it. Release `D`.
  2. Press `E`, then hold each of `W`, `A`, `S`, `D` for a second.
  3. Wait 60 seconds, watching the HUD and the terminal.
  4. Press `P`. Start the stopwatch.
  5. Wait for the `Energy level 95%` log and note the stopwatch time.
- **Expected result:**
  - Step 1: the player stops as soon as `P` is pressed; the log shows `[Game] Paused.`
  - Step 2: nothing moves and no `[Interaction]` log appears.
  - Step 3: the HUD does not change and no `Energy level` log appears.
  - Step 4: `[Game] Resumed.` The HUD does not jump; a 60-second drain would visibly shorten it by about 24 pixels.
  - Step 5: `Energy level 95%` appears about 20 seconds after resuming, completing about 25 seconds of active play.
- **Pass criterion:** No drain, movement or interaction while paused, and the paused time is not consumed on resume.

### 7.5 Automatic Pause on Focus Loss and Minimize

#### MV-05 — Automatic pause

- **Goal:** The game pauses by itself when its window loses the focus or is minimized through the real window manager.
- **Requires logs:** Yes.
- **Setup:** Continues S2 after MV-04, with the game running and active.
- **Steps:**
  1. **Focus loss:** click inside the terminal, leaving the game window visible. Wait 60 seconds, watching the game window and the terminal.
  2. Click inside the game window. (This is MV-06, step 1.)
  3. **Minimize:** minimize the game window, with `Super+H` or the window's minimize button. Wait 60 seconds.
  4. Restore it from the dock or with `Alt+Tab`. (This is MV-06, step 2.)
- **Expected result:**
  - Step 1: exactly one `[Game] Auto-paused: window inactive.` log. The visible game window is frozen: the HUD does not change and no `Energy level` log appears.
  - Step 3: exactly one `Auto-paused` log, even if the window manager also reports a focus change. No `Energy level` log appears while minimized.
  - No other log is repeated while the window is inactive.
- **Pass criterion:** Both actions pause the game, with one log per transition and no drain while inactive.

### 7.6 Resume After Focus Gain or Restore

#### MV-06 — Resuming from the automatic pause

- **Goal:** The game resumes when the window becomes active again, without consuming the inactive time, without leftover input, and without lifting a manual pause.
- **Requires logs:** Yes.
- **Setup:** Part of S2, interleaved with MV-05 as noted there.
- **Steps:**
  1. **Focus gain** (MV-05, step 2): look at the HUD and the terminal when the window regains the focus.
  2. **Restore** (MV-05, step 4): same as step 1, after restoring the window.
  3. **Manual pause kept:** press `P`. Click inside the terminal, then back inside the game window. Hold `D` for a second. Press `P`.
  4. **No stuck keys:** hold `D` so the player walks. While still holding it, press `Alt+Tab` to switch to the terminal, release `D` there, then `Alt+Tab` back to the game. Do not touch any key for 5 seconds.
  5. **Repeated switching:** press `Alt+Tab` back and forth quickly five times, ending on the game.
- **Expected result:**
  - Steps 1 and 2: exactly one `[Game] Auto-pause lifted: window active again.` log each time. The HUD does not jump (60 seconds would be about 24 pixels), and the next `Energy level` log comes about 25 seconds of active play after the previous one, not counting the inactive time.
  - Step 3: `Paused.`, then one `Auto-paused` and one `Auto-pause lifted` log, but no `Resumed.` until `P` is pressed again. The player does not move while `D` is held.
  - Step 4: when the game comes back, the player is not moving by itself.
  - Step 5: `Auto-paused` and `Auto-pause lifted` logs alternate, one per real transition, and the game ends active and responsive.
- **Pass criterion:** Every resume consumes no inactive time, a manual pause survives focus changes, and no key remains held after switching windows.

### 7.7 Switch and Exit

#### MV-07 — Switch and exit visibility and behavior

- **Goal:** The switch and the exit look and react as expected with the real keyboard.
- **Requires logs:** No; the logs are useful evidence.
- **Setup:** Session S3. `./build-logs-on/FairyLights`.
- **Steps:**
  1. From the starting position, press `E`. Then press `E` again.
  2. Use the "To the exit" recipe and press `E`.
  3. Press `R`, then `Enter`, to restart.
  4. Press `E` to activate the switch. Use the "Far corner" recipe. Then hold `A` until the switch is visible again, and release it.
  5. Press `R`, then `Enter`.
- **Expected result:**
  - Step 1: the first `E` turns the lever yellow and the exit green, both its threshold and its wall tile, at once. The second `E` turns the lever dark and the exit red again.
  - Step 2: the exit flashes white briefly and turns red again; the terminal shows `The exit is locked.` The game continues.
  - Step 4: as the player walks away, the switch fades into the dark and disappears, while the exit stays green. When the switch is lit again, its lever is still yellow.
  - Step 5: the room restarts with the switch inactive and the exit red.
- **Pass criterion:** Each state change is immediately visible and clear, and the switch keeps its state while hidden.

### 7.8 Recharge Crystals

#### MV-08 — Crystal visibility, halo, interaction and consumption

- **Goal:** The crystal looks as designed at every light level, and collecting it recharges the lantern once.
- **Requires logs:** Yes, to confirm the recharge values.
- **Setup:** Continues S3 after MV-07, after its restart, at the starting position.
- **Steps:**
  1. Use the "Far corner" recipe. Wait there until the `Energy level 75%` log (about 125 seconds after the restart), watching the crystal.
  2. **Approach:** press `A` briefly, about a quarter of a second, and release it. Repeat about six times, waiting a second after each press, until the crystal is fully inside the light. The player walks left along the room's far wall, towards the crystal.
  3. **Observe:** after each press, while the player stands still, compare the crystal's color and halo with the previous stop.
  4. **Reach it:** hold `A` until the player stops at the corner. The player is then 0.71 tiles from the crystal, within the interaction range of 0.85.
  5. Press `E`, looking at the HUD.
  6. Press `E` again.
  7. Use the "Far corner" recipe.
- **Expected result:**
  - Step 1: the crystal stays visible and recognizable while unlit, with a dim blue diamond and a faint halo. The halo does not light the floor around it or reveal anything.
  - Steps 2 and 3: at each stop the crystal and its halo are brighter than at the previous one, up to the full blue color, with no sudden jumps.
  - Step 4: the player stops next to the crystal. Nothing is collected until `E` is pressed.
  - Step 5: the crystal and its halo disappear, and the HUD bar grows at once by about a quarter of its missing part. Logs: `[RechargeCrystal] Crystal consumed: Blue (25%).` and `[Lantern] Recharge 25%: … -> ….`, where the new value is the old one plus 25% of the missing energy, rounded up to a tenth.
  - Step 6: nothing happens; the log shows `[Interaction] No eligible object in range.`
  - Step 7: the crystal does not reappear.
- **Pass criterion:** The crystal is always readable, brightens with the light, and is consumed once with the expected recharge.

### 7.9 Depleted State and Residual Glow

#### MV-09 — Low light, depletion and residual glow

- **Goal:** As the lantern runs out, the switch becomes unusable and then hidden, and once depleted the player stays readable and able to recover.
- **Requires logs:** Yes (as a clock).
- **Setup:** Continues S4 after MV-03. The player has stood still at the starting position since the restart of MV-02, step 2, and the switch is inactive and within range.
- **Steps:**
  1. When the `Energy level 10%` log appears (450 s), press `E`.
  2. When the `Energy level 5%` log appears (475 s), press `E`.
  3. Wait without moving until the `Depleted.` log (500 s).
  4. Walk around the room with `WASD`, including past the switch's position.
  5. Use the "To the crystal" recipe and press `E`.
- **Expected result:**
  - Step 1: the switch toggles: the lever turns yellow and the exit green.
  - Step 2: the switch is still visible, but does not toggle. Logs: `[Interaction] Skipped object at (3.5, 3.5): light … < 0.25.` and `No eligible object in range.`
  - Between steps 2 and 3, the switch fades out of sight.
  - Step 3: the HUD bar is empty, its border dim red, and the `!` disappears. The room is uniformly dark, and a small warm glow appears on the floor beneath the player. The crystal is still visible.
  - Step 4: the player stays visible and moves normally, and the glow follows the player's feet. The glow does not reveal the switch or light the floor around it.
  - Step 5: the crystal is collected; the log shows `Recharge 25%: 0.0 -> 25.0.` The light returns at once, the residual glow disappears, and the HUD shows a quarter of the bar in the normal color, without `!`.
- **Pass criterion:** Each threshold behaves as expected, the depleted player stays readable, and the crystal recovers the lantern.

### 7.10 Room Restart

#### MV-10 — Restart confirmation and full restore

- **Goal:** The restart confirmation is clear and safe, and a restart restores the whole room from an advanced state.
- **Requires logs:** No; the logs are useful evidence.
- **Setup:** Continues S4 after MV-09: energy at about 25%, switch active, exit green, crystal collected, player in the corner.
- **Steps:**
  1. Press `P`. Press `R`.
  2. With the confirmation open, press `P`, then `E`, then hold `D` for a second.
  3. Click inside the terminal, then back inside the game window.
  4. Press `Esc`.
  5. Hold `D` for a second.
  6. Press `P` to resume. Press `R`, then `Enter`.
  7. Watch for 5 seconds without touching the keyboard.
- **Expected result:**
  - Step 1: `Paused.`, then the title changes to `Restart room? Enter: confirm | Esc: cancel`.
  - Step 2: only `Enter` and `Esc` are handled while the confirmation is open. `P` does not change the pause state: no `Resumed.` log. `E` does not interact: no `[Interaction]` log. The player does not move, the HUD does not drain, and the title keeps the confirmation.
  - Step 3: the focus change only produces the `Auto-paused` and `Auto-pause lifted` logs; the confirmation stays open.
  - Step 4: the title returns to `Fairy Lights` and nothing in the room changes.
  - Step 5: the game is still paused, as before the confirmation: the player does not move and the HUD does not drain.
  - Step 6: `Resumed.`, then, after `Enter`, at once: the player is back at the starting position with full light, the HUD is full and yellow, the switch is inactive, the exit red, and the crystal is back with its halo. Logs: `Room restart confirmed.`, the reset of each element, and `Room restarted: player (4.0, 3.0), energy 100.0.`
  - Step 7: the game is not paused: the energy drains again.
- **Pass criterion:** While the confirmation is open, no key other than `Enter` or `Esc` changes the pause state or allows any gameplay action; `Esc` changes nothing; `Enter` restores every room element at once.

### 7.11 Complete Room

#### MV-11 — Solving the room

- **Goal:** The room can be solved from start to end by a player.
- **Requires logs:** No. Run with logs OFF.
- **Setup:** Session S1, after MV-01, in the same game.
- **Steps:**
  1. From the starting position, press `E`.
  2. Use the "To the exit" recipe and press `E`.
  3. Run `echo $?`.
- **Expected result:**
  - The exit turns green after step 1.
  - At step 2, the terminal shows `You escaped the room!` and the window closes at once.
  - The exit code is `0`, and no `[DEBUG]` line appears with logs OFF.
- **Pass criterion:** The room is solved with the expected message and exit code, and no debug output appears.

### 7.12 Closing the Game

#### MV-12 — Closing the window

- **Goal:** The game closes normally from any state.
- **Requires logs:** No. Run with logs OFF.
- **Setup:** Session S1, after MV-11.
- **Steps:**
  1. Start the game and close it with the window's close button during play. Run `echo $?`.
  2. Start the game, press `P`, and close it with `Alt+F4`. Run `echo $?`.
  3. Start the game, press `R`, and close it with the close button while the confirmation is open. Run `echo $?`.
- **Expected result:** In every case the window closes at once, the exit code is `0`, and no error message appears in the terminal.
- **Pass criterion:** All three closes are clean.

## 8. Results

All 12 manual tests were executed, organized in the sessions of [Section 6](#6-sessions), and all of them met their pass criteria. The notes record what was observed, including any deviation from the documented steps; they add no measurement beyond the log lines quoted. One deviation was observed, in MV-08.

**Commit or working tree:** _not recorded_\
**Environment:** _not recorded_\
**Date:** _not recorded_\
**Tester:** _not recorded_

| ID    | Area                          | Session | Status | Notes |
| ----- | ----------------------------- | ------- | ------ | ----- |
| MV-01 | Initial room state            | S1      | PASS   | The initial room state was as expected. |
| MV-02 | Energy drain                  | S4      | PASS   | Energy drained both while moving and while standing still. |
| MV-03 | HUD and low-energy warning    | S4      | PASS   | The low-energy HUD warning was shown. |
| MV-04 | Manual pause                  | S2      | PASS   | The manual pause stopped movement, interaction and drain; resuming did not consume the paused time. |
| MV-05 | Automatic pause               | S2      | PASS   | Focus loss and minimizing each produced a single pause transition, with no drain and no repeated logs. |
| MV-06 | Resume from automatic pause   | S2      | PASS   | Resuming did not consume the inactive time, the manual pause was preserved, no key stayed held, and fast focus changes behaved correctly. More than five window switches were performed. |
| MV-07 | Switch and exit               | S3      | PASS   | The locked exit, the switch, the unlocking and the working exit behaved as expected. |
| MV-08 | Recharge crystal              | S3      | PASS   | The crystal brightened progressively, the recharge was correct, the crystal disappeared, and later interactions were rejected. **Deviation:** step 1 asks to wait for the `Energy level 75%` log, but the recharge took place at about 90.3% energy, before that point. The pass criterion was still met: the crystal recovered 25% of the missing energy, with the expected rounding up to a tenth. Observed log: `[DEBUG] [Lantern] Recharge 25%: 90.3 -> 92.8.` |
| MV-09 | Depleted state and glow       | S4      | PASS   | The switch was usable at 10% and visible but not usable at 5%; the depleted state was reached, and the crystal was collected at 0%. |
| MV-10 | Room restart                  | S4      | PASS   | The confirmation blocked `P`, `E` and movement; `Esc` kept the pause; `Enter` restored the whole room. |
| MV-11 | Complete room                 | S1      | PASS   | The room was completed. |
| MV-12 | Closing the game              | S1      | PASS   | The game closed normally during play, while paused, and while the restart confirmation was open. |

## 9. Not Covered Manually

These behaviors are covered only by automated tests, because a manual test is not possible or would add nothing:

| Behavior                                                  | Reason                                                                                               | Automated coverage                          |
| --------------------------------------------------------- | ---------------------------------------------------------------------------------------------------- | ------------------------------------------- |
| A crystal is not consumed while the lantern is full       | The lantern starts draining in the first frame, so it is never full when the player reaches a crystal | `InteractiveObjectsTests`, `LanternTests`   |
| Resume through a maximize event                           | The window is not resizable, so it cannot be maximized                                               | `GameIntegrationTests`                      |
| Keys pressed while the window is minimized                | A minimized window receives no keys                                                                  | `GameIntegrationTests`                      |
| Several window events and a key in the same frame         | Cannot be produced reliably by hand                                                                  | `GameIntegrationTests`                      |
| Using the exit while depleted                             | Requires a second full drain; the rule is the same as in darkness                                    | `GameIntegrationTests`                      |
| Exact energy values, intensities and recharge rounding    | Already checked exactly                                                                              | `LanternTests`, `LightingSystemTests`       |

## 10. Limitations

- The game has no way to set the lantern's energy, so the low-energy and depleted tests require about 8.5 minutes of real play (session S4). Adding a shortcut would change production code and is outside FL-07.4.
- Timing is measured with a stopwatch and human reactions, so time checks use a ±5 second tolerance.
- The HUD shows no numbers; exact energy values come from the debug logs.
- Focus and minimize events depend on the window manager. The checklist targets GNOME on X11; other environments, such as Wayland sessions, may report these events differently and must be recorded with their results.
