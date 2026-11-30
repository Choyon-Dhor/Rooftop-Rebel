# Rooftop Rebels — Milestone 7 Stability & Regression Test Plan

## 1. Overview & Test Environment

This document records the stability audit, bug fixes, regression test cases, execution results, and known limitations for **Rooftop Rebels** across Milestones 1–7.

- **Compiler**: `C:\Program Files\CodeBlocks\MinGW\bin\g++.exe` (MinGW-W64 GCC 8.1.0, `x86_64`)
- **Graphics / Windowing Stack**: OpenGL Fixed-Function Pipeline (`opengl32`, `glu32`) + FreeGLUT (`freeglut`)
- **Build Configurations Verified**:
  1. **Code::Blocks Default (`gnu++14`, 2-TU inline build)**:
     `g++.exe -Wall -g -Iinclude main.cpp src/Renderer.cpp -lfreeglut -lopengl32 -lglu32 -o RooftopRebels.exe`
  2. **Strict Multi-TU Release (`c++17`, 6-TU pedantic build)**:
     `g++.exe -std=c++17 -static-libgcc -static-libstdc++ -Iinclude -Wall -Wextra -Wpedantic -Werror -O2 main.cpp src/Renderer.cpp src/Player.cpp src/Physics.cpp src/Level.cpp src/Camera.cpp -lfreeglut -lopengl32 -lglu32 -o RooftopRebels.exe`

---

## 2. Summary of Stability Fixes in Milestone 7

1. **Frame-Rate Invariant Horizontal Integration (`src/Physics.cpp`)**:
   - *Issue*: Vertical motion used trapezoidal integration (`0.5f * (prevVy + newVy) * dt`), whereas horizontal motion used first-order Euler (`player.getVx() * dt`), causing slight horizontal position drift (~2–3 px) during acceleration across different substep sizes (e.g., 120 Hz vs. 240 Hz).
   - *Fix*: Updated horizontal position integration in `Physics::stepLevelPhysics` and `Physics::stepPhysics` to use trapezoidal integration (`0.5f * (prevVx + player.getVx()) * dt`), matching vertical integration.
2. **Simultaneous Opposite-Direction + Wall-Jump Input Guard (`src/Physics.cpp`)**:
   - *Issue*: In `Physics::updateWallSurfaceContact`, wall contact required `vx <= 1.0f` (left wall) or `vx >= -1.0f` (right wall). If the player pressed the opposite directional key (`D` or `A`) on the exact same substep as `W` (Wall Jump), Step 2's air acceleration changed `vx` by `11.25 px/s` (`> 1.0f`), clearing wall contact immediately before Step 3 checked `player.isOnWallSurface()`.
   - *Fix*: Relaxed the anti-relatch velocity threshold in `Physics::updateWallSurfaceContact` to `+/- 50.0f` (well above a single substep's `11.25 px/s` air acceleration, while still well below the `+/- 215.0f` wall-jump kick velocity).
3. **Multi-Substep Game-Over Freeze (`src/Physics.cpp`, `src/Level.cpp`)**:
   - *Issue*: When the player lost their final life (`m_lives` reaching `0`) on the first substep of a multi-substep frame (e.g., at 30 FPS or 60 FPS), remaining substeps in the same `Physics::update` call continued advancing the respawned player and level timer before `main.cpp` transitioned to `GameState::GameOver`.
   - *Fix*: Stopped `m_timerRunning` immediately inside `Level::handlePlayerFailure` when `m_lives <= 0` and added an early return `if (level.isCompleted() || level.getLives() <= 0) return;` at the top of `Physics::stepLevelPhysics`.
4. **Slide Activation on Landing (`src/Physics.cpp`)**:
   - *Issue*: Holding Slide (`S` / `Down`) while airborne only reduced the hitbox height on the substep *after* landing rather than the exact landing substep.
   - *Fix*: Called `updateSlidingState(player, input, level, 0.0f)` immediately upon landing in `Physics::stepLevelPhysics`.
5. **Corrupt / Missing Best-Time File Safety (`src/Level.cpp`)**:
   - *Issue*: Calling `Level::loadBestTime` on an instance with an existing in-memory best time did not reset `m_bestTime = -1.0f` when the target file was missing or contained corrupt/non-numeric text, and `saveBestTime` did not enforce the upper sanity bound (`< 36000.0f`).
   - *Fix*: Reset `m_bestTime = -1.0f` at the start of `loadBestTime` and unified the validity bounds (`0.05f < timeSeconds < 36000.0f`) across `loadBestTime` and `saveBestTime`.
6. **Zero-Dimension Window Resize Guard & Visual Pool Reset (`src/Renderer.cpp`, `main.cpp`)**:
   - *Issue*: `Renderer::handleReshape` guarded `height <= 0` but not `width <= 0` (which can occur when minimizing a window on Windows), and restarting a run near the start point (`jumpDist <= 120.0f`) did not clear active particles/trail nodes.
   - *Fix*: Added `if (width <= 0) width = 1;` and `std::max(1, ...)` viewport clamping in `Renderer::handleReshape`, and explicitly called `Renderer::clearVisualEffects()` in `startOrRestartRun()` and `continueFromCheckpoint()` in `main.cpp`.

---

## 3. Regression & Stability Test Cases

| ID | Test Case | Steps to Reproduce | Expected Result | Actual Result | Status |
|---|---|---|---|---|---|
| **TC-01** | **Compiler Warnings & Pedantic Build** | Compile all 6 translation units with `g++.exe -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2` and compile the 2-TU Code::Blocks Debug target with `-Wall -g`. | Zero errors and zero warnings in both build modes; `RooftopRebels.exe` links cleanly. | Both commands exited with code `0` and produced zero warnings or errors. | **PASS** |
| **TC-02** | **Header Includes, Declarations & Dual Build Compatibility** | Build both the 2-file target (`main.cpp src/Renderer.cpp`) and the 6-file target (`main.cpp src/Renderer.cpp src/Player.cpp src/Physics.cpp src/Level.cpp src/Camera.cpp`). | No missing `<algorithm>` / `<cstddef>` headers, no duplicate symbols, and no undefined references. | Both 2-TU and 6-TU builds linked cleanly with all symbols resolved. | **PASS** |
| **TC-03** | **Player Movement Across Frame Rates & Lag Clamping** | Simulate a `0.50s` run-and-jump trajectory at `30 FPS`, `60 FPS`, `120 FPS`, and `240 FPS`, plus a `0.50s` (`2 FPS`) lag spike while descending toward Rooftop 1. | Horizontal position and jump apex match within `< 2.5 px` across 30/60/120/240 FPS; the `0.50s` lag spike clamps to `MAX_DELTA_TIME (0.05s)` and lands cleanly on `y = 210` without tunneling. | Final `X` and peak `Y` matched across all 4 frame rates; lag-spike descent landed at `y = 210.0` with `grounded == true`. | **PASS** |
| **TC-04** | **Landing & Solid Collision Edge Cases** | 1) Land with 1 px horizontal overlap (`x = 369.0` on `[40, 360]`). 2) Step 1 px past edge (`x = 371.0`). 3) Stand on `LowObstacle` (`y = 191`). 4) Run into `StaticBarrier` (`x = 960`). 5) Jump into underside of `SlideBarrier` (`bottom = 238`). | 1) Lands at `y = 210`. 2) Transitions to falling (`!grounded`). 3) Remains stable on obstacle top with zero horizontal ejection. 4) Stops at `x = 950`, `vx = 0`. 5) Clamps head at `top <= 238`, `vy = 0`. | All 5 collision edge cases resolved to exact expected coordinates and velocities. | **PASS** |
| **TC-05** | **Sliding Hitbox Reduction & Low-Ceiling Guard** | Slide under Rooftop 1 `SlideBarrier` (`[210, 280]`, clearance `28 px`), release `S` and press `Space` while underneath, then slide clear (`x > 290`). Also land while holding `S`. | Hitbox height drops `50 -> 24` preserving `bottom = 210`; standing up and jumping are blocked while under the barrier; height restores to `50` automatically once clear; landing with `S` held enters slide immediately. | Hitbox remained `24 px` under barrier (`canStandUp == false`), restored to `50 px` past `x = 290`, and activated immediately on landing with `S` held. | **PASS** |
| **TC-06** | **Wall-Jump Direction, Repeatability & Open-Air Guard** | 1) Press `W` in open air (`x = 500, y = 250`). 2) Jump onto Right Wall (`x = 2025`), press `W` to kick left to Left Wall (`x = 1937`), hold `D` + press `W` to kick right onto Rooftop 6 (`y = 310`). | 1) Open-air wall jump is rejected. 2) Right Wall kick sets `vx = -215, vy = +635`; Left Wall kick sets `vx = +215, vy = +635` even when holding `D` simultaneously; player lands on Rooftop 6 (`y = 310`). | Open-air guard held; bidirectional wall-jump sequence climbed the shaft and landed on Rooftop 6 (`x >= 2049, y = 310`). | **PASS** |
| **TC-07** | **Camera Boundaries & Level Completion** | Move player at `x = 250` (below threshold `380`), `x = 1500` (mid-level), and `x = 3150` (near `maxX = 3200`), then intersect `FinishPoint` (`[3040, 3084]`). | Camera stays at `0.0` before threshold, tracks `playerX - 380` in mid-level (`1120.0`), clamps to `2200.0` at level end, and `completeLevel()` fires once and freezes the timer. | Camera clamped to `[0.0, 2200.0]`, tracked `1120.0` at `x = 1500`, and `completeLevel()` transitioned once. | **PASS** |
| **TC-08** | **Checkpoint Activation, Respawning & Loop Guard** | Reach Checkpoint 1 (`x = 1360, y = 195`), fall below `fallLimitY (-80)`, and verify respawn coordinates and `respawnGuardTimer`. | Checkpoint 1 activates (`respawn = 1366, 195`); falling decrements lives by 1, resets velocity to `(0, 0)`, repositions player at `(1366, 195)`, and sets `respawnGuardTimer = 0.20s`. | Player respawned at `(1366, 195)` with zero velocity and active `0.20s` hazard guard. | **PASS** |
| **TC-09** | **Game State Machine & Multi-Substep Game-Over Clamp** | Transition across `MainMenu -> Playing -> Paused -> Playing -> GameOver -> Playing -> Victory`, and trigger final life loss (`lives: 1 -> 0`) during a `0.05s` (6-substep) frame with `moveRight = true`. | Timer pauses in `MainMenu`, `Paused`, and `GameOver`; final life loss stops remaining substeps in the same frame so the player stays at exact respawn X (`1366.0`). | All state transitions succeeded; player remained at `x = 1366.00` with timer stopped on the exact substep `lives` reached `0`. | **PASS** |
| **TC-10** | **Timer Formatting & Best-Time Persistence Safety** | Format `0.0f` and `65.432f`; save `24.50f` to disk; test `loadBestTime` against missing files, `"CORRUPT_SAVE_DATA"`, and `"-12.34"`. | Formats as `"00:00.00"` and `"01:05.43"`; valid record persists and reloads; missing, non-numeric, or negative save files safely reset `hasBestTime()` to `false`. | All formatting and file-corruption edge cases passed without throwing or retaining stale values. | **PASS** |
| **TC-11** | **Window Resizing & Aspect-Ratio Viewport Math** | Invoke `Renderer::handleReshape` with `1000x600` (5:3), `1920x1080` (16:9 wide), `800x1000` (4:5 tall), and `0x0` (minimized). | `1000x600` -> `(0, 0, 1000, 600)`; `1920x1080` -> pillarboxed `(60, 0, 1800, 1080)`; `800x1000` -> letterboxed `(0, 260, 800, 480)`; `0x0` -> clamped to `>= 1x1`. | All 4 reshape configurations produced exact expected viewport rectangles. | **PASS** |
| **TC-12** | **Memory & Fixed-Pool Visual Effects Stability** | Simulate `1,000` continuous frames of `Renderer::updateVisualEffects` with rapid jumps, landings, slides, and state changes; audit codebase for heap allocations and GL matrix stack balance. | Zero per-frame heap allocations; `s_trailNodes[8]` and `s_particles[64]` ring buffers wrap safely without overflow; every `glPushMatrix()` has a matching `glPopMatrix()`. | 1,000-frame stress test completed with zero crashes, leaks, or out-of-bounds accesses. | **PASS** |

---

## 4. Known Limitations & Unperformed Interactive Tests

1. **Interactive Physical Monitor Inspection (Not Performed in Automated CLI Harness)**:
   - *Why*: Automated regression tests run in a non-interactive command-line session without a human operator physically dragging the window border or visually inspecting bitmap font kerning on a monitor.
   - *Mitigation*: `Renderer::handleReshape` viewport letterboxing/pillarboxing calculations (`1000x600`, `1920x1080`, `800x1000`, `0x0`) and fixed virtual ortho projection (`[0, 1000] x [0, 600]`) were verified programmatically in `TC-11`, and all HUD/overlay text coordinates were verified to stay strictly within their bracketed panel bounds.
2. **Bitmap Font Scaling at Extreme Sub-SD Window Sizes**:
   - *Limitation*: FreeGLUT bitmap fonts (`GLUT_BITMAP_TIMES_ROMAN_24`, `GLUT_BITMAP_HELVETICA_18/12/10`) render at fixed pixel sizes in screen space rather than scaling vectorially when the physical window is shrunk far below `1000x600` (e.g., `< 500x300`). At standard (`1000x600`) and larger (`1920x1080`) resolutions, all HUD and modal text remains crisp and readable.
3. **Single-Course Architecture**:
   - *Limitation*: By design for Milestones 1–7, the game features a single handcrafted 8-rooftop cyberpunk time-trial sector (`[0, 3200]`) with local best-time persistence in `best_time.txt` rather than an external database or multi-level campaign loader.
