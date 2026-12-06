# Simulation context

## What we simulate

A **simplified virtual car**: three nodes talking over one CAN bus (`vcan0`).

- **Engine**: sends its speed (RPM) and its temperature.
- **Brake**: sends whether the brake is pressed and the pedal position.
- **Dashboard**: listens to the bus, displays the values and checks that the other nodes are still alive.

Each node sends a regular **heartbeat**. If a node goes silent for too long, the dashboard declares it lost.

Message IDs, payloads and periods are defined in [protocol.md](protocol.md).