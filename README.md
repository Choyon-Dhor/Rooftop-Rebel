# Rooftop Rebels

A fast-paced 2.5D cyberpunk parkour action-runner and time-trial game built in C++ using the OpenGL fixed-function pipeline and FreeGLUT on Windows.

---

## Milestone Status Overview

- [x] **Milestone 0: Environment Setup & Toolchain Discovery** (Completed)
- [x] **Milestone 1: Rendering Foundation & Scene Construction** (Completed)
- [x] **Milestone 2: Player Movement & Physics Controller** (Completed)
- [x] **Milestone 3: Level System & Scrolling Camera** (Completed)
- [x] **Milestone 4: Parkour Mechanics & Game States** (Completed)
- [x] **Milestone 5: Time Trial & User Interface** (Completed)
- [x] **Milestone 6: Visual Polish** (Completed)
- [x] **Milestone 7: Stability & Regression Testing** (Completed — see [`docs/TEST_PLAN.md`](file:///c:/Users/suman/Documents/ALL%20Projects/Rooftop-Game/docs/TEST_PLAN.md))

---

## Toolchain & Environment Specifications

| Component | Detected Version / Path | Architecture |
|---|---|---|
| **Primary C++ Compiler** | `C:\Program Files\CodeBlocks\MinGW\bin\g++.exe` (GCC 8.1.0 MinGW-W64) | 64-bit (`x86_64`) |
| **Secondary C++ Compiler** | `C:\MinGW\bin\g++.exe` (GCC 6.3.0 MinGW.org) | 32-bit (`i586`) |
| **IDE** | `C:\Program Files\CodeBlocks\codeblocks.exe` (Code::Blocks 20.03) | 64-bit compatible |
| **FreeGLUT Headers** | `C:\Program Files\CodeBlocks\MinGW\x86_64-w64-mingw32\include\GL\freeglut.h` | 64-bit headers |
| **FreeGLUT Library** | `C:\Program Files\CodeBlocks\MinGW\x86_64-w64-mingw32\lib\libfreeglut.a` | 64-bit import lib |
| **FreeGLUT Runtime DLL** | `C:\Windows\freeglut.dll` | 64-bit PE (`pei-x86-64`) |
| **OpenGL Dev Libs** | `C:\Program Files\CodeBlocks\MinGW\x86_64-w64-mingw32\lib\libopengl32.a`, `libglu32.a` | 64-bit |
| **OpenGL System DLLs** | `C:\Windows\System32\opengl32.dll`, `glu32.dll` | 64-bit |

> **Architecture Requirement:** FreeGLUT and OpenGL libraries on this machine are 64-bit (`x86_64`). Always compile with the 64-bit MinGW-w64 compiler bundled with Code::Blocks (`C:\Program Files\CodeBlocks\MinGW\bin\g++.exe`).

---

## Key Features

1. **Frame-Rate Independent Physics & Parkour Controller** (`include/Player.h`, `include/Physics.h`):
   - Sub-stepped (`<= 1/120s`) trapezoidal integration with safe delta-time clamping (`MAX_DELTA_TIME = 0.05s`).
   - Smooth horizontal acceleration, braking, ground/slide/air friction, jump buffering, overhead ceiling collision checks, and swept platform-top landing resolution.
   - **Power-Sliding (`S` / `Down`)**: Reduces collision hitbox height from `50 px` to `24 px` while preserving feet bottom `Y`, preventing stand-up underneath low overhead `SlideBarrier` gates.
   - **Designated Wall Jumping (`W` / `Up`)**: Bidirectional wall-slide damping and kick impulses away from designated neon green `WallJumpSurface` walls.
2. **Multi-Mission Campaign, Dynamic Hazards & Scrolling Camera** (`include/Level.h`, `include/MapManager.h`, `include/MapDefinition.h`, `include/Camera.h`):
   - **All 3 Maps Unlocked from Start** via the interactive **Mission Sector Select** (`[M]`, `[1/2/3]`, `[A/D]`, `[Left/Right]`, or mouse click) with per-map themed previews, difficulty, estimated duration, collectible progress, and best times.
   - **Map 01: Neon District (`[0, 24500]`)**: Extended 6-sector cyberpunk skyline preserving the classic opening rooftops and 3 original data shards, expanding into dual upper/lower skyways, hover-trams, wall-jump shafts, collapsing walkways, 7 checkpoints, and 10 collectibles.
   - **Map 02: Industrial Wasteland (`[0, 24900]`)**: Smelter megastructure featuring horizontal/vertical freight cranes, collapsing slag catwalks, periodic scorching steam vents, pressurized `SteamBoost` updraft towers lifting runners onto optional overhead girder routes, 6 checkpoints, and 10 collectibles.
   - **Map 03: NEXUS Corporate Spire (`[0, 23600]`, vertical ascent to `y = 1440`)**: Multi-tier skyscraper climb with 4 vertical wall-jump elevator shafts, orbital gondolas, phased timed laser security gates, fragile glass sky-chasms, vertical camera tracking, heightened NEXUS Drone pursuit, 7 checkpoints, 12 collectibles, and a Data-Core Extraction Helipad.
   - **Multi-Type Collectibles (`DataFragment` System)**: Encrypted Data Shards (`+150 pts`), Energy Cores (`+250 pts`, restores `+1` life up to 4 and grants temporary shield), and NEXUS Access Keys (`+400 pts`, jams active NEXUS Security Drone Lock-On & resets cooldown).
3. **Procedural Cyberpunk Music & Event-Driven SFX Engine** (`include/AudioEngine.h`, `src/AudioEngine.cpp`, linked via `-lwinmm`):
   - 100% original procedurally synthesized stereo cyberpunk music loops (Main Menu, Neon District, Industrial Wasteland, NEXUS Corporate Spire, Victory, Game Over) and 27 event-driven action SFX mixed simultaneously with soft-limiting and proximity-modulated drone hover ambience (no copyrighted third-party assets).
   - Independent Master, Music, and SFX volume controls, global Mute (`[V]`), smooth pause ducking, and deduplicated track switching.
4. **2.5D Cyberpunk Cityscape, Articulated Runner, NEXUS Security Drone & Time-Trial UI** (`include/Renderer.h`, `include/CityRenderer.h`, `include/PlayerRenderer.h`, `include/Drone.h`, `include/DroneRenderer.h`, `include/DataFragment.h`, `include/FragmentRenderer.h`):
   - `MM:SS.HH` digital stopwatch excluding menu and pause time, with per-map best-time files (`best_time.txt`, `best_time_map2.txt`, `best_time_map3.txt`) and campaign progress persistence (`campaign_progress.txt`).

---

## Build & Run Instructions

### Option 1: Build & Run from PowerShell (Command Line)

Run the following commands from the repository root (`c:\Users\suman\Documents\ALL Projects\Rooftop-Game`):

#### Compile (Strict Release Build):
```powershell
& "C:\Program Files\CodeBlocks\MinGW\bin\g++.exe" -std=c++17 -static-libgcc -static-libstdc++ -Iinclude -Wall -Wextra -Wpedantic -Werror -O2 main.cpp src/AudioEngine.cpp src/Renderer.cpp src/CityRenderer.cpp src/PlayerRenderer.cpp src/DroneRenderer.cpp src/Drone.cpp src/FragmentRenderer.cpp src/DataFragment.cpp src/MapManager.cpp src/Player.cpp src/Physics.cpp src/Level.cpp src/Camera.cpp -lfreeglut -lopengl32 -lglu32 -lwinmm -o RooftopRebels.exe
```

#### Compile (Code::Blocks Compatible Debug Build):
```powershell
& "C:\Program Files\CodeBlocks\MinGW\bin\g++.exe" -std=c++17 -Wall -g -Iinclude main.cpp src/AudioEngine.cpp src/Renderer.cpp src/CityRenderer.cpp src/PlayerRenderer.cpp src/DroneRenderer.cpp src/Drone.cpp src/FragmentRenderer.cpp src/DataFragment.cpp src/MapManager.cpp src/Player.cpp src/Physics.cpp src/Level.cpp src/Camera.cpp -lfreeglut -lopengl32 -lglu32 -lwinmm -o bin/Debug/RooftopRebels.exe
```

#### Run:
```powershell
.\RooftopRebels.exe
```

---

### Option 2: Build & Run in Code::Blocks IDE

1. Open [`RooftopRebels.cbp`](file:///c:/Users/suman/Documents/ALL%20Projects/Rooftop-Game/RooftopRebels.cbp) in **Code::Blocks 20.03** (**File -> Open...**).
2. Select the **Debug** or **Release** target in the toolbar.
3. Press **`F9`** (**Build -> Build and run**).

---

## Controls

| Key | Action |
|---|---|
| **[A / D]** or **[Left / Right Arrow]** | Move left and right (or cycle missions in Mission Select) |
| **[Space]** | Jump (or quick-launch / deploy / recover) |
| **[S]** or **[Down Arrow]** | Slide under low overhead barriers (while grounded) |
| **[W]** or **[Up Arrow]** | Wall jump when touching a designated neon green wall surface |
| **[M]** | Open Mission Select (or return to Main Menu from Mission Select) |
| **[1 / 2 / 3]** or **Left Click** | Direct card selection / launch inside Mission Select |
| **[N]** | Advance directly to the next mission on Victory |
| **[V]** | Toggle audio mute |
| **[- / =]** | Decrease / Increase Music volume |
| **[[ / ]]** | Decrease / Increase SFX volume |
| **[9 / 0]** | Decrease / Increase Master volume |
| **[P]** | Pause / Resume time trial |
| **[R]** | Restart current mission from the beginning (`00:00.00`) |
| **[Enter]** | Open Mission Select from Main Menu, or deploy selected mission |
| **[Esc]** or **[Q]** | Exit game |

---

## Testing & Verification

See [`docs/TEST_PLAN.md`](file:///c:/Users/suman/Documents/ALL%20Projects/Rooftop-Game/docs/TEST_PLAN.md) for the complete Milestone 7 regression test matrix, reproduction steps, actual results, and known limitations.
