# Rooftop Rebels

A fast-paced 2D retro action-runner built in C++ using OpenGL fixed-function pipeline and FreeGLUT on Windows.

---

## Milestone Status Overview

- [x] **Milestone 0: Environment Setup & Toolchain Discovery** (Completed)
- [x] **Milestone 1: Rendering Foundation & Scene Construction** (Completed)
- [ ] **Milestone 2: Player Movement & Physics Controller** (Upcoming)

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

> **Architecture Requirement:** FreeGLUT and OpenGL libraries on this machine are 64-bit (`x86_64`). You **must** compile with the 64-bit MinGW-w64 compiler from Code::Blocks (`C:\Program Files\CodeBlocks\MinGW\bin\g++.exe`).

---

## Milestone 1: Rendering Foundation Highlights

1. **Window & Coordinate System**:
   - Initial window size: `1000 x 600`.
   - Consistent orthographic coordinate system: `[0, 1000] x [0, 600]`.
   - **Aspect-Ratio-Locked Viewport (Letterboxing/Pillarboxing)**:
     Window resizing and fullscreen mode maintain 100% visibility of all scene objects without distortion or clipping.
2. **Atmosphere & Scenery**:
   - Dark futuristic night sky with vertical gradient and cyber-moon energy sphere.
   - **Three Parallax Skyline Layers**:
     - *Layer 1 (Distant)*: Tall dark purple/indigo silhouettes with communications spires and faint window grids.
     - *Layer 2 (Midground)*: Water towers, antennas, and neon magenta top trims.
     - *Layer 3 (Near Background)*: Closer building silhouettes with glowing cyan ledges and facade struts.
3. **Playable Rooftops & Ground**:
   - Neon abyss / horizon fog baseline at the city bottom.
   - 4 distinct rooftop platforms featuring **visible top surface slabs**, **darker side faces with panel grooves**, and **neon trim edge runners** (cyan & magenta).
4. **Geometric Player Character**:
   - Staged on the starting rooftop at `(160, 210)`.
   - Cyber-runner silhouette with cybernetic boots, tech-jacket, glowing cyan visor, and fluttering magenta tech-scarf.
5. **HUD & Controls**:
   - Stylized bitmap game title `"ROOFTOP REBELS"` with magenta drop-shadow.
   - Subtitle badge and control guide.

---

## Build & Run from Command Line (PowerShell)

### Compile:
```powershell
& "C:\Program Files\CodeBlocks\MinGW\bin\g++.exe" -Iinclude -Wall -Wextra -Werror -O2 main.cpp src/Renderer.cpp -lfreeglut -lopengl32 -lglu32 -o RooftopRebels.exe
```

### Run:
```powershell
.\RooftopRebels.exe
```

### Controls:
- **[ESC]** or **[Q]**: Safely exit the application.
- Standard **[X]** window button triggers safe shutdown callback.

---

## Opening & Running in Code::Blocks

A preconfigured project file [`RooftopRebels.cbp`](file:///c:/Users/suman/Documents/ALL%20Projects/Rooftop-Game/RooftopRebels.cbp) is ready in the repository root:

1. Open `RooftopRebels.cbp` in **Code::Blocks** (**File -> Open...**).
2. Press **`F9`** (or **Build -> Build and run**).

The project configuration automatically includes:
- Include path `include/` and `C:/Program Files/CodeBlocks/MinGW/x86_64-w64-mingw32/include`
- Source files `main.cpp` and `src/Renderer.cpp`
- Libraries `freeglut`, `opengl32`, `glu32`
