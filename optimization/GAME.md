# Collision integration and historical live diagnostics

Use the [fixed-tick benchmark](BENCHMARK.md) for controlled comparisons. This page preserves earlier observations made before benchmark integration. The current [game directory](game/) contains later Stage 2 builds. `make comparison` places fresh builds in `optimization/build/game/`.

## Live diagnostic procedure

Copy `ago-ref.bin`, `ago-adl.bin` and the non-`b` scripts in [game/](game/) to the SD root. Match the binaries and checksums from one build. From MOS:

| Scenario | Reference A | ADL B | Seed | Starting wave |
|---|---|---|---:|---:|
| Normal start | `EXEC /ref1.txt` | `EXEC /adl1.txt` | 123 | 1 |
| Higher initial load | `EXEC /ref10.txt` | `EXEC /adl10.txt` | 4242 | 10 |

Keep clock, console, MOS, VDP and Mode 129 constant. Alternate AB, BA, AB. Record 60 seconds from the first gameplay frame without touching controls. Separate rounds at game over: restart resets diagnostics and reapplies the seed. Compare at least the first 20 seconds or the shorter first round, and mark UFO activity. Identical seeds and inputs synchronize simulation ticks, not wall time.

Record each roughly 120-tick interval. FPS estimates submissions/s. MIN is the running minimum since reset, not a series to average. A/S/P/U/E are instantaneous counts of rocks, player shots, particles, UFO and enemy shots. TXMAX is the peak gameplay packet size in bytes including swap, excluding diagnostics and sound. Compare median and worst intervals per run. Record hardware, versions, image, seed, wave, run, round, time, counters, score and events.

## Live photos

Eight [Console8 photos](pics/) from 2026-12-16. Filename prefix `ChatGPT Image Dec 16, 2026, `. They capture different moments and loads and cannot establish an average or a paired rate improvement. Approximate 60 FPS saturation may hide CPU headroom.

| Filename suffix | FPS | MIN | A | S | P | U | E | TXMAX |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `03_14_18 PM_ref1.jpg` | 24.5 | 22.2 | 9 | 3 | 6 | 0 | 0 | 529 |
| `03_14_25 PM_ref1.jpg` | 12.0 | 12.0 | 14 | 0 | 10 | 1 | 0 | 553 |
| `03_14_30 PM_adl1.jpg` | 39.0 | 28.5 | 4 | 1 | 0 | 0 | 0 | 409 |
| `03_14_34 PM_adl1.jpg` | 29.0 | 28.5 | 12 | 2 | 10 | 0 | 0 | 541 |
| `03_15_35 PM_ref10.jpg` | 51.0 | 16.7 | 1 | 2 | 6 | 0 | 0 | 337 |
| `03_15_42 PM_ref10.jpg` | 13.0 | 12.0 | 15 | 1 | 12 | 0 | 0 | 553 |
| `03_15_48 PM_adl10.jpg` | 24.0 | 16.7 | 15 | 1 | 12 | 0 | 0 | 565 |
| `03_15_55 PM_adl10.jpg` | 25.7 | 12.0 | 12 | 0 | 0 | 0 | 0 | 361 |

For manual testing see the [checklist](../tests/README.md), especially edge and corner collisions, shots just before wrap, hyperspace, input, audio and return to MOS.

## Implementation

Pre-benchmark integration based on v0.2.0 `3e9e8e968854905f44d5b5a6ca50c8e12a6d45d3`, AgonDev 0.23 ADL `-Oz`. **Historical sizes**, not current distributables:

| Variant | Selection | Game | Kernel |
|---|---|---:|---:|
| Reference | `HIT=ref` | 41,204 Bytes | 351 Bytes |
| ADL | Default, `HIT=adl` | 40,885 Bytes | 174 Bytes |
| Combined C | `HIT=combo` | 41,076 Bytes | 223 Bytes |

The original REF image matched the baseline. Comparison builds use the internal name `agonoids.bin` before copying. The [Makefile](../Makefile) fixes object order independently of filesystem enumeration. The default game calls `_hit_adl` directly from seven collision sites. The [assembly](../src/hit_adl.asm) is shared with HIT LAB, which adds `s32_adl` separately. [hit.h](../include/hit.h) checks ABI widths, little-endian layout, world, Q8 and radius limits. The portable COMBO requires `int` of at least 24 bits.

The ADL routine saves IX, uses six local stack bytes, reads `a`, `b`, `r` at IX+6/+9/+12 and returns 0 or 1 in UHL. It assumes normalized positions and radii 0–50. Truncate the difference before folding. Reject X before loading Y; three `MLT` instructions handle the bounded circle test including tangency. See [proof and limits](RANGES.md). Tests check actual calling convention, runtime positions and radii beyond the compile-time assertions.

## Historical interactive trace

Inclusive model cycles between the first and last submissions in 1,200-tick interactive traces. These figures predate the fixed-tick harness, native physics and rendering changes.

| Seed / wave | ADL calls | REF cycles | ADL cycles | COMBO cycles | ADL reduction |
|---|---:|---:|---:|---:|---:|
| 123 / 1 | 14,969 | 194,864,258 | 160,866,429 | 163,817,103 | 17.45 % |
| 4242 / 10 | 25,297 | 303,041,470 | 245,455,845 | 250,580,307 | 19.00 % |

Historical digests across all three variants:

```text
123/1    db5e8071060c333113b8ddf7228aaa9629c5fe8776adc895831e36ee6d560950
4242/10  cddc041bed0d4ab3b02e4cd51a5a2534fdea444b66ff3eecb1c93babd24e4d81
```

`make -C optimization trace CEMU="$CEMU"` now compares the current three variants with [game_trace.py](game_trace.py). It checks mutable state, RNG, diagnostic text, the command buffer and packet lengths. The model replaces external I/O. It cannot verify physical display, controls or sound.

## Runtime and reproduction

Use [the full build and test commands](../HANDOVER.md#validation). `make HIT=ref` and `make HIT=combo` produce separately named binaries in `bin/`, not the original 0.2.0 game. All variants retain current physics and rendering. With `AGONDEV_SOURCE` set to the absolute path of an AgonDev checkout including v0.23, [audit.py](audit.py) compares map members and checks licenses, the local MIT helper and excluded objects. The v0.2.0 and 0.2.1 maps contain the same 106 members. See [notices](../THIRD-PARTY-NOTICES.md).
