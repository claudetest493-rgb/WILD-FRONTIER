# WILD FRONTIER

A modern third-person open-world prototype written in C++ (no off-the-shelf game engine).

## Current scope
- C++20 application shell with a procedural outdoor scene and third-person camera.
- Keyboard/mouse controls on desktop; the renderer and input layer are isolated for a future Android input adapter.
- Dedicated multiplayer server and matchmaking are planned as separate targets.
- Target: 60 FPS with adaptive quality; this is a performance goal, not a guarantee until tested on target hardware.

## Build
Requirements: CMake 3.24+, a C++20 compiler, OpenGL 3.3-capable GPU, and internet access for CMake FetchContent dependencies.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Run `WildFrontier` from the build output directory.

## Controls
- WASD: move
- Mouse: orbit camera
- Shift: sprint
- Space: jump
- Escape: quit

## Multiplayer design target
Three server instances maximum, 30 concurrent players per instance. Matchmaking allocates a player to an available instance and provisions the next instance only when the current one reaches capacity. The current commit is the rendering/application foundation; it does **not** claim online multiplayer is implemented yet.

## Status
Early source foundation. No APK/EXE release has been built or validated yet.