# Protocol specification

## Nodes

| Node | Sends | Listens to |
|------|-------|------------|
| Brake | BRAKE_DATA, BRAKE_HB | ENGINE_HB (to detect engine loss) |
| Engine | ENGINE_DATA, ENGINE_HB | BRAKE_HB (to detect brake loss), DASH_HB (to detect dashboard loss) |
| Dashboard | DASH_HB | everything |

## Bus

- Bitrate: 500 kbit/s
- Standard 11-bit IDs (0x000 to 0x7FF). Lower ID = higher priority on the bus.

## ID allocation and periods

| Priority | Message | ID | DLC | Sender | Period |
|----------|---------|-------|-----|--------|--------|
| 1 (highest) | BRAKE_DATA | 0x004 | 2 | Brake | 10 ms |
| 2 | BRAKE_HB | 0x00C | 2 | Brake | 1000 ms |
| 3 | ENGINE_DATA | 0x010 | 3 | Engine | 100 ms |
| 4 | ENGINE_HB | 0x030 | 2 | Engine | 1000 ms |
| 5 (lowest) | DASH_HB | 0x200 | 2 | Dashboard | 1000 ms |

Design choices:
- Braking is safety-critical, so it gets the lowest ID.
- Engine data comes next: an engine fault may require stopping the system, a display fault does not.
- IDs are grouped by node: each heartbeat sits right after its node's data. As a result, BRAKE_HB wins arbitration over ENGINE_DATA (to justify).
- Gaps are left between IDs so new messages can be added without renumbering.

Period choices:
- BRAKE_DATA, 10 ms: at 100 km/h a car travels about 30 cm in 10 ms.
- ENGINE_DATA, 100 ms: coolant temperature changes slowly, but engine speed changes fast; 100 ms keeps the tachometer smooth. Both signals share one frame, so the faster need sets the period.
- Heartbeats, 1000 ms: they only say "I am alive".

## Payloads

Physical value = raw value × factor + offset.
Multi-byte signals are **little-endian** (Intel byte order): least significant byte first.
Decoding must use shifts (`data[0] | (data[1] << 8)`), never `memcpy`, so the code gives the same result on any CPU.

### BRAKE_DATA (0x004, DLC 2)

| Byte | Signal | Type | Factor | Offset | Range | Unit |
|------|--------|------|--------|--------|-------|------|
| 0 | brake_pressed | uint8 | 1 | 0 | 0 = released, 1 = pressed | - |
| 1 | pedal_position | uint8 | 1 | 0 | 0 to 100 | % |

`brake_pressed` and `pedal_position` are separate signals, as in a real car where the brake switch is a separate sensor (redundancy).

### ENGINE_DATA (0x010, DLC 3)

| Byte | Signal | Type | Factor | Offset | Range | Unit |
|------|--------|------|--------|--------|-------|------|
| 0-1 | engine_speed | uint16, little-endian | 1 | 0 | 0 to 8000 | rpm |
| 2 | coolant_temp | uint8 | 1 | -40 | -40 to 150 (raw 0 to 190) | °C |

- engine_speed needs 13 bits (2^13 = 8192); 16 bits are used for simplicity.
- coolant_temp uses an offset of -40 so negative temperatures fit in an unsigned byte.

### Heartbeats (BRAKE_HB, ENGINE_HB, DASH_HB, DLC 2)

| Byte | Signal | Type | Values |
|------|--------|------|--------|
| 0 | node_state | uint8 | 0 = FAULT, 1 = OK, 2 = BOOT |
| 1 | counter | uint8 | 0 to 255, wraps to 0 |

- FAULT is 0 on purpose: a frame wrongly filled with zeros is read as a fault, which is the safe side.
- The counter increases on every heartbeat. If it stops changing, the node is stuck even though it still transmits. A jump in value reveals lost frames.
- 8 bits are enough: the receiver only checks that the value changed since the last frame.

## Bus load

| Message | Frames per second |
|---------|-------------------|
| BRAKE_DATA | 100 |
| ENGINE_DATA | 10 |
| 3 heartbeats | 3 |
| **Total** | **113** |

- A standard frame with 3 data bytes is 71 bits (SOF 1, ID 11, RTR 1, IDE 1, r0 1, DLC 4, data 24, CRC 15 + delimiter 1, ACK 1 + delimiter 1, EOF 7, interframe space 3), before bit stuffing.
- Worst-case estimate: 80 bits per frame for every message, stuffing included (the largest frame, applied to all).
- 113 × 80 = 9040 bit/s, so 9040 / 500 000 ≈ **1.8 %** bus load.
- This is a pessimistic estimate: the real load is slightly lower. The usual target is to stay below 30 to 50 %.

## Node loss

- A node is declared **lost** when no heartbeat is received for **3000 ms** (3 × the heartbeat period). This tolerates one or two lost frames without false alarms.

| Lost node | Reaction |
|-----------|----------|
| Brake | Dashboard shows an alert. Engine enters a **degraded mode** (limited power) instead of stopping dead, since cutting the engine while driving is dangerous too. |
| Engine | Dashboard shows an alert. The brake does nothing special. |
| Dashboard | No display left, so the warning must come from elsewhere. The **engine** node monitors DASH_HB and turns on a hard-wired warning lamp. |
