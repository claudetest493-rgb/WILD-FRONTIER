# Multiplayer architecture

## Implemented transport layer
The current C++ desktop client and `WildFrontierServer` communicate over UDP:
- The server binds to UDP port 27015 by default (an optional command-line port overrides it).
- A server accepts at most 30 client endpoints.
- `JOIN` returns a stable session ID for that endpoint, or `FULL` when all 30 seats are occupied.
- `MOVE x y z` updates a player's reported position and broadcasts a `STATE` snapshot.
- `LEAVE` frees the endpoint immediately.
- The server expires peers after 15 seconds without valid movement.
- The client retries joining and drops its local online state after four seconds without a server response.

The automated UDP integration test exercises capacity, overflow rejection, malformed coordinate rejection, snapshots, and leave/rejoin behavior.

## What is not implemented
This transport is a development prototype, not a secure or authoritative online game. It does not provide encrypted/authenticated sessions, server-authoritative physics or collision, lag compensation, anti-cheat, persistent accounts, internet deployment, or robust NAT traversal. A client can currently report arbitrary coordinates within broad numeric bounds. Do not expose this server directly to untrusted public traffic.

## Three-server matchmaking target
The capacity policy in `src/matchmaking.cpp` models three server slots with 30 players each (90 total) and a FIFO wait queue. When a seat is freed, it assigns the oldest queued token and exposes the concrete server ID and port through `takeAssigned()`. This remains an in-process policy component only; it does not launch servers or allocate clients over the network.

The intended production topology is:
1. A coordinator owns up to three healthy server instances.
2. It provisions the next instance only when all active instances are full, up to the 90-player cap.
3. It assigns each joining client to a server using server-reported occupancy, never a client-supplied player count.
4. When a seat becomes free, it assigns the oldest queued request.
5. Health checks and lifecycle management retire or replace failed instances.

Before public deployment, this design still needs authenticated short-lived join tokens, encrypted transport, server-authoritative simulation, health reporting, automated provisioning, abuse protection, and load testing.

## Android
The current renderer and window/input layer use desktop GLFW and OpenGL 3.3. Android requires a separate EGL/OpenGL ES 3 rendering and touch-input integration plus a real Gradle/NDK APK build. No Android APK is currently produced.
