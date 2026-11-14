# Rooftop Rebels — Architecture & Project Plan

## 1. Project Overview & Vision

**Rooftop Rebels** is a fast-paced 2D retro action-runner built from scratch in modern C++ utilizing pure OpenGL and FreeGLUT on Windows. Players leap across neon-lit city rooftops, dodging obstacles, fighting corporate sentries, and maintaining flow and momentum under a night skyline.

### Guiding Principles
- **Minimal External Dependencies**: Pure C++ (standard library), OpenGL 1.x/2.x pipeline (hardware accelerated, highly portable), and FreeGLUT for windowing and event polling.
- **Deterministic Fixed-Timestep Loop**: Physics and game logic update at a fixed tick rate (e.g., 60 Hz) independent of display framerate to guarantee consistent jump mechanics and collision behavior.
- **Clean Separation of Concerns**: Modular decomposition into Window/Input, Rendering, Physics/Math, Entities, and Game State Management.
- **Zero-Guessing Development**: Incremental progression, verifying each subsystem before layering additional complexity.

---

## 2. Directory Structure Plan

```text
Rooftop-Game/
├── docs/
│   └── ARCHITECTURE.md          # Architectural plan & technical specifications
├── include/
│   ├── Core/
│   │   ├── Engine.hpp           # Game loop, window init, lifecycle management
│   │   ├── Input.hpp            # Keyboard & mouse event polling and state
│   │   └── Time.hpp             # High-resolution delta time and frame timer
│   ├── Graphics/
│   │   ├── Camera.hpp           # 2D viewport, follow-cam, screen shake
│   │   ├── Renderer2D.hpp       # Primitive batching, quads, lines, sprites
│   │   └── TextRenderer.hpp     # HUD and bitmap text rendering via GLUT
│   ├── Physics/
│   │   ├── Vec2.hpp             # 2D vector mathematics
│   │   ├── AABB.hpp             # Axis-aligned bounding boxes
│   │   └── Collision.hpp        # Box-box intersection & resolution
│   ├── Entities/
│   │   ├── Entity.hpp           # Base active game object
│   │   ├── Player.hpp           # Player state, physics controller, jump logic
│   │   ├── Building.hpp         # Procedural rooftop platforms
│   │   └── Obstacle.hpp         # Hazards, spikes, gaps, barriers
│   └── States/
│       ├── GameState.hpp        # State interface (Enter, Update, Render, Exit)
│       ├── MenuState.hpp        # Title screen & instructions
│       └── PlayState.hpp        # Active gameplay state
├── src/
│   ├── Core/
│   ├── Graphics/
│   ├── Physics/
│   ├── Entities/
│   ├── States/
│   └── main.cpp                 # Application entry point & callback registration
├── bin/                         # Compiled binaries (Debug/Release)
├── RooftopRebels.cbp            # Native Code::Blocks project file
└── README.md                    # Environment, toolchain, and build guide
```

---

## 3. Subsystem Architecture

### 3.1 Core Subsystem (`Core/`)
- **Engine**: Owns the main application loop, orchestrates state transitions, and hooks into GLUT callbacks (`glutDisplayFunc`, `glutKeyboardFunc`, `glutTimerFunc`, `glutCloseFunc`).
- **Input**: Maintains keyboard bitsets (`keyDown`, `keyPressed`, `keyReleased`) to differentiate continuous actions (running) from one-shot events (jumping).
- **Time**: Implements delta time computation via `std::chrono::high_resolution_clock` or `glutGet(GLUT_ELAPSED_TIME)`. Accumulates time to drive a fixed physics step:
  $$\Delta t_{\text{physics}} = \frac{1}{60}\text{ s}$$

### 3.2 Rendering Subsystem (`Graphics/`)
- **Camera2D**: Tracks the player smoothly with horizontal damping (`lerp`). Supports screen-shake offsets for impacts and landings.
- **Coordinate Space**: Orthographic projection via `glOrtho(0, virtualWidth, 0, virtualHeight, -1, 1)`. All rendering coordinates operate in logical pixel units regardless of physical window resolution.
- **Parallax Background**: Multi-layer background scrolling (distant stars, skyscraper silhouettes, foreground railings) creating depth.
- **HUD & Typography**: Utilizes `glutBitmapCharacter` for crisp retro arcade score, health, and combo counters.

### 3.3 Physics & Collision Subsystem (`Physics/`)
- **Kinematic Controller**: Player movement driven by velocity and acceleration:
  $$v_{y} \leftarrow v_{y} - g \cdot \Delta t$$
  $$p \leftarrow p + v \cdot \Delta t$$
- **AABB Collision**: Axis-Aligned Bounding Box checks against platform tops, sides, and hazard boundaries.
- **Platform Snapping**: Precise landing detection with coyote-time buffer and jump-buffering for responsive platformer feel.

### 3.4 Game State Machine (`States/`)
- Finite State Machine (`FSM`):
  - **Title/Menu**: Start game, controls preview, high scores.
  - **Playing**: Active rooftop run with procedural generation and score multiplier.
  - **Paused**: Game freeze with overlay.
  - **Game Over**: Summary screen with score breakdown and quick restart.

---

## 4. Incremental Development Roadmap

| Milestone | Scope | Deliverables |
|---|---|---|
| **Milestone 0 (Complete)** | **Environment Setup** | Toolchain discovery, compiler verification, Code::Blocks configuration, minimal dark-screen window test, safe exit callbacks. |
| **Milestone 1 (Complete)** | **Rendering Foundation** | 1000x600 window, orthographic aspect-ratio-locked viewport, 3 parallax skyline layers, multi-layer rooftops with distinct top/side faces, geometric player character, stylized HUD and control hints. |
| **Milestone 2** | **Player Physics & Controls** | 2D vector math, kinematic player controller (run, jump, gravity, ground detection), AABB collision. |
| **Milestone 3** | **Rooftop Generation** | Procedural building spawning, variable gaps, heights, parallax city background layers. |
| **Milestone 4** | **Hazards & Collectibles** | Antennas, gaps, speed boosts, coins/tokens, score and multiplier mechanics. |
| **Milestone 5** | **Game State & HUD** | Start menu, game over screen, HUD (score, speed, distance), restart flow, audio integration. |
| **Milestone 6** | **Polish & Optimization** | Visual juice (screen shake, jump squash/stretch, particle sparks), performance tuning, final build. |
