# Architecture

## Runtime layers

1. **Hardware adapters** — TFT display, six buttons, buzzer and ESP32 storage.
2. **Services** — monotonic/runtime time, trusted UTC anchor, Wi-Fi/NTP and
   save repository.
3. **Pure rules** — care actions, time progression, battle and evolution.
4. **Content** — species definitions, balance profiles and evolution edges.
5. **UI state** — compact Chinese labels, menu state and short animations.

Pure-rule modules avoid Arduino dependencies where possible. They are compiled
with a desktop C++17 compiler for fast validation.

## Save V4

V4 alternates between two NVS records. Each record contains a format marker,
version, payload length, sequence number and CRC32. Load selects the newest
valid sequence only after checking record length, field ranges and checksum.
Save writes the inactive slot, reads it back and compares the bytes before the
new sequence becomes authoritative.

Legacy V1/V2/V3 data is read-only during migration. A failed migration does
not destroy the last valid legacy record.

## Offline time

There is no independent battery-backed RTC. The device stores a last trusted
UTC anchor and, after NTP or manual time becomes trustworthy again, applies a
bounded offline delta. Clock rollback or missing trust never produces guessed
growth.

## Partition layout

| Name | Offset | Size | Purpose |
|---|---:|---:|---|
| NVS | `0x9000` | `0x5000` | settings and save records |
| OTA data | `0xE000` | `0x2000` | boot metadata |
| app0 | `0x10000` | `0x300000` | firmware application |
| SPIFFS | `0x310000` | `0xE0000` | reserved filesystem |
| coredump | `0x3F0000` | `0x10000` | crash diagnostics |

Only one application slot exists, so this layout does not provide A/B OTA
rollback. That trade-off must remain explicit in release documentation.
