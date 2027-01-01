# Multiplayer architecture

## Capacity policy
- A server accepts at most 30 reservations.
- A new slot is provisioned only when every active slot is full.
- At most three slots are created (90 players total).
- When all three are full, new requests enter a FIFO wait queue.
- When a player leaves, the oldest queued request is assigned to the freed seat.

The allocator in `src/matchmaking.cpp` is an in-process policy component, **not yet a network service**. Production multiplayer still needs authenticated sessions, an authoritative simulation process per server, health checks, persistence, encrypted transport, deployment automation, and load testing. Do not expose the current allocator as a public matchmaking endpoint until those pieces exist.

## Planned topology
A coordinator owns the three server slots. Each game server runs an authoritative world simulation and reports health and occupancy to the coordinator. Clients receive a server address and short-lived join token; they never choose a server by trusting a client-supplied player count.
