# WILD FRONTIER

A C++20 third-person open-world prototype built without a commercial game engine.

## Implemented prototype
- OpenGL 3.3 renderer with depth testing, back-face culling, fog, and batched triangle submission.
- Procedurally generated rolling terrain that streams around the player as they travel.
- Forest, river surface animation, third-person explorer avatar, jump/gravity, walk and sprint.
- Live FPS counter in the desktop window title.
- Three collectible relic shards with proximity collection and mission-complete state.\n- UDP multiplayer client/server transport groundwork: join, movement updates, and remote-player snapshots; the client accepts an IPv4/hostname server via `WILDFRONTIER_SERVER`.\n- CMake build and automated matchmaking-capacity unit tests.

## Desktop controls
- **WASD** — move relative to camera direction.
- **Hold right mouse button and move mouse** — orbit camera.
- **Shift** — sprint.
- **Space** — jump.
- **Escape** — quit.

## Build
Requirements: CMake 3.24+, C++20 compiler, OpenGL 3.3-capable graphics driver, Python 3 with Jinja2, and internet access for CMake FetchContent dependencies.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

Run `WildFrontier` from the build output directory.

## Multiplayer capacity prototype
The matchmaking policy currently models up to three server slots, each capped at 30 player reservations. It assigns a new slot when the previous active slots are full and queues additional reservations after 90. This is **not yet online multiplayer**: there is no network transport, authentication, dedicated authoritative game-server process, deployment, or client connection flow.

## Platform and release status
The current playable client still uses desktop GLFW and OpenGL 3.3. Android input/rendering integration and APK packaging are not implemented. Windows EXE and dedicated-server artifacts are produced only after the Windows CI build succeeds. The 60 FPS figure is a target, not a verified guarantee; benchmark on target hardware before making that claim.

This is an in-progress prototype, not a final game release.
