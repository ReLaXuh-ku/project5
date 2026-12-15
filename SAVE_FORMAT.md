# Game save format, version 1

Files use the `.gsv` extension. All multibyte values are unsigned little-endian byte sequences; signed integers use fixed-width two's-complement encoding. No C++ object layout or STL representation is written.

## Header (26 bytes)

| Offset | Size | Meaning |
|---:|---:|---|
| 0 | 12 | ASCII `GAME_SAVE_V1`, with no terminator |
| 12 | 2 | File format version, `uint16`, currently 1 |
| 14 | 8 | Payload byte count, `uint64` |
| 22 | 4 | CRC32 of payload, `uint32` |

The maximum complete file size is 64 MiB. The payload must exactly fill the remainder of the file.

CRC uses CRC-32/ISO-HDLC: reflected polynomial `0xEDB88320` (normal polynomial `0x04C11DB7`), initial value `0xFFFFFFFF`, input/output reflected, final XOR `0xFFFFFFFF`. The ASCII bytes `123456789` produce `0xCBF43926`.

## Primitive encodings

- `uint8`, `uint16`, `uint32`, `uint64`: exact-width little-endian.
- `int32`: 4-byte two's-complement little-endian.
- `PositionData`: `x` and `y`, each signed 16-bit little-endian.
- `bool`: one byte, only `0` or `1` accepted.
- Enum: one byte, underlying value is the enum's declared ordinal; out-of-range values are rejected.
- Vector: `uint32` element count followed by that many elements, in vector order.
- There are no string fields in the current DTO schema.

## Payload field order

1. `GameMemento.schema_version` (`uint32`, currently 1).
2. Map: width (`int32`), height (`int32`), cell vector.
3. Unit vector.
4. Building vector.
5. Progress: next object ID, player base ID, enemy base ID (`int32` each), movement-task vector, movement-generation vector.

Each cell is: position; terrain enum and terrain position; unit ID; building ID; `has_neutral_object`; neutral payload (type enum, position, active bool). The neutral payload is encoded even when the flag is false and ignored in that case; a placed neutral object is represented only once, in its cell.

Each unit is: object ID; UnitType; player bool; position; health, maximum health, armor, attack, range, speed (`int32`); death-logged and death-notified bools; Worker payload (storage, task enum, target, progress, required progress, generation); Spy stolen-resource storage. Worker and Spy payloads are present for every unit; only the matching dynamic unit type uses that payload.

Storage is capacity, wood amount, stone amount (`int32` each). A building is: object ID; BuildingType; player bool; position; health, maximum health, armor (`int32`); BuildingState; level, construction progress/required, upgrade progress/required (`int32`); then Barracks payload (health/armor bonus); Warehouse payload (storage, capacity per level, health/armor bonus); Hospital payload (power, power upgrade bonus, health/armor bonus); Laboratory payload (health/armor bonus, three researched bools, current ResearchType, researching bool, progress, required, generation); Base payload (storage, capacity per level, health/armor bonuses, max buildings/units, buildings/units per level, current buildings/units, then warehouse IDs, registered unit IDs, registered building IDs as `int32` vectors). These tagged payload slots are always encoded; the building's `BuildingType` selects the applicable one.

A movement task is unit ID, requested target, reachable target, route vector, next-step index (`uint64`), generation (`uint64`). A movement-generation entry is unit ID (`int32`) and generation (`uint64`).

## Bounds

- Entire file: 64 MiB.
- Cells: 1,000,000.
- Units, buildings, movement tasks, movement generations, and each Base ID list: 100,000.
- Each movement route: 1,000,000 positions.
- Current DTO has no strings, so no string-length bound applies.

The decoder checks the fixed bounds before reserving collection storage, validates enum and bool encodings, checks exact payload length and rejects trailing bytes. It also checks map dimensions and cell coverage, coordinate bounds, unique object IDs and placements, resource capacities, base references, and active route geometry/generation links. Schema or file-format changes require a version change.
