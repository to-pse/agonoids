# AGONOIDS 0.2.1 performance results

The standard AgonDev 0.23 `-Oz` build uses the ADL collision kernel, native 24-bit physics intermediates and the optimized renderer. The release adds punctuation fixes and version labels to the measured Stage 3 code. The archived games still identify as **0.2.0**. [Source snapshots and replay commands](../HANDOVER.md#resume-here) · [Further work](NEXT.md).

## What changed on Console8

Each comparison ran 3,600 simulation ticks in Mode 129 with three lives, FULL/FAST, sound off and UFOs, damping and hyperspace on. W1 starts at wave 1 with seed 123; W10 at wave 10 with seed 4242. Each row represents one pair per scenario. The two later stages measured their own baseline again.

| Change | W1 submissions/s | W10 submissions/s | Change W1 / W10 | Intervals ≥8 MOS ticks W1 / W10 |
|---|---:|---:|---:|---:|
| [1. Original C → ADL collisions](BENCHMARK.md) | 40.8395 → 45.3829 | 32.4820 → 36.2132 | +11.13% / +11.49% | 86 → 48 / 87 → 42 |
| [2. ADL → native physics](NATIVE24.md) | 45.2789 → 45.3996 | 36.2299 → 36.4797 | +0.27% / +0.69% | 51 → 48 / 40 → 37 |
| [3. Native physics → faster rendering](RENDERER.md) | 45.4994 → 46.2614 | 36.2465 → 37.2460 | +1.67% / +2.76% | 52 → 44 / 40 → 29 |

Rates use `120 × submitted frames / MOS ticks` before rounding. The display truncates to tenths (Stage 3: 46.2 / 37.2). All 12 pages reported 59 complete windows, zero game overs and the expected final hash: W1 `10A1CA66`, W10 `1B78125C`. These are **submissions, not physical refreshes**. The first reference adds the benchmark to the original C game; the released 0.2.0 had no fixed-tick mode. The runs show fewer long gaps under load. They do not establish statistical significance, especially for Stage 2.

## CPU model and memory

The [collision benchmark](HARDWARE.md) measured an 11.42× speedup for the synthetic `field` loop on Console8 at `-Oz` (11.36× in the model). That factor applies to the loop alone. With one frame per tick, Stage 2 saved 3.75% / 3.43% in `play_tick` and 2.28% / 2.16% in the timed loop. Stage 3 removed 14 wide division sites, saving 56.25% / 56.65% in `render` and 22.66% / 21.50% in the timed loop. The model omits real I/O waits.

Fixed-tick games: REF 42,916 → ADL 42,722 → NATIVE24 43,146 → RENDER 43,484 bytes (separate BASE labels in the reports). The 0.2.1 game is 43,973 bytes versus 41,204 for v0.2.0. Stage 3 and release: 286 bytes of initialized writable data and 5,750 bytes of BSS; `Body` 15 and `Ship` 19 bytes. The largest observed stack drop below entry to `render` was 194 bytes, not a bound for the whole program.

## Evidence and regression coverage

* [Original live diagnostics and integration](GAME.md), [fixed-tick protocol](BENCHMARK.md), [physics](NATIVE24.md) and [renderer](RENDERER.md). Each later stage compared 7,200 complete state snapshots and gameplay packets byte for byte. The interactive REF/ADL/COMBO traces agree over 1,200 ticks per scenario. Hardware hashes check the final state only.
* [Collision equivalence and arithmetic bounds](RANGES.md), [generated code](CODEGEN.md), [division reproducer](repro.c) and [optimization request](ISSUE.md). The [post-increment correctness issue](POST-INCREMENT.md) is separate. Neither draft has been filed.
* [HIT LAB procedure](CONSOLE8.md), [results](results/) and [hardware comparison](HARDWARE.md). All builds contain all kernels and tables. Sizes include test infrastructure and do not predict the game size.

| MOS image | Kernel flags | Bytes |
|---|---|---:|
| [hit-Oz.bin](bin/hit-Oz.bin) | `-Oz` | 47,128 |
| [hit-Os.bin](bin/hit-Os.bin) | `-Os` | 47,128 |
| [hit-O2.bin](bin/hit-O2.bin) | `-O2` | 47,163 |
| [hit-O3.bin](bin/hit-O3.bin) | `-O3` | 47,189 |

The [checksums](bin/SHA256SUMS) cover ADL images for address `0x040000`. A clean rebuild reproduced all four. `make -C optimization all` regenerates these tracked lab images; compare against the original manifest and avoid committing accidental rebuilds. The `game/`, `physics/` and `renderer/` images are historical measurement inputs. New comparison builds go to ignored `build/`.

| Test | Coverage per build |
|---|---|
| GCC `-Oz`, `-Os`, `-O2`, `-O3` and `-O1` with ASan/UBSan | 30,361,448 collision cases, 3 × 128 Q8 vectors, all 65,536 short bit patterns |
| Linked eZ80 tests, all four levels | 25,058 pairs and 3 × 128 Q8 values including ADL; stack, IX and return checks |
| Direct and batch calls | Seven collision columns × six profiles × 128 pairs; 39 C scalar probes × 128; 63 two-block checksums; ADL division with 128 values and 2,560 edge/remainder cases |
| Synthetic MOS I/O | All 63 cells reach ≥240 synthetic ticks and `DONE`; this validates control flow only |
| Fab CLI 1.2.6 | Quark MOS 1.04: all four levels; Console8 MOS 2.3.3 Rainbow: `-Oz`, `-O2`. Load, self-test and exit only |

The host sweep covers all directed axis differences at each of 51 radii, direct and folded pixel boxes, tangencies and one million seeded pairs, not every possible 2D combination. Host `int` is wider than target `int`. The linked tests exercise ADL widths, signs, seams, corners, both argument orders and the intentionally different `raw` control.

## CPU model

Mean cycles per call, rounded, over 128 inputs, including callees but excluding the calling loop. The CEmu core uses flat RAM and one bus cycle per byte including fetches, without interrupts, DMA, additional waits or a real MOS/VDP.

| Level / profile | ref | bias | early | native | combo | adl |
|---|---:|---:|---:|---:|---:|---:|
| `-Oz` field | 2,417 | 1,155 | 1,341 | 1,456 | 327 | 123 |
| `-Oz` mixed | 2,540 | 1,270 | 1,950 | 1,573 | 530 | 155 |
| `-Oz` xmiss | 2,413 | 1,147 | 1,237 | 1,447 | 304 | 118 |
| `-Oz` ymiss | 2,481 | 1,206 | 2,489 | 1,512 | 567 | 181 |
| `-Oz` close | 2,878 | 1,586 | 2,874 | 1,903 | 945 | 204 |
| `-Oz` seams | 2,843 | 1,577 | 2,840 | 1,892 | 940 | 237 |
| `-Os` field | 2,417 | 1,155 | 1,341 | 1,456 | 327 | 123 |
| `-O2` field | 2,393 | 1,114 | 1,356 | 1,426 | 309 | 123 |
| `-O3` field | 2,393 | 1,113 | 1,356 | 1,426 | 305 | 123 |

[cpu.csv](results/cpu.csv) also gives minima, maxima and `batch_256` totals including input loads, caller and checksum. For `-Oz field`, REF/COMBO/ADL/empty take 643,967 / 108,865 / 56,697 / 35,359 cycles per 256 calls. Gross ratios are 5.92× and 11.36× versus 7.39× and 19.60× for the isolated cores. At `close`, gross ratios are 2.85× and 9.84×.

## Reproduction

Use AgonDev 0.23, GNU Make, GCC with ASan/UBSan, Python 3 and a full Git checkout. Set `AGONDEV_SOURCE` to the absolute path of a [runtime checkout](../THIRD-PARTY-NOTICES.md) with the v0.23 tag. Set `CEMU` to [CEmu core b0277d17](https://github.com/CE-Programming/CEmu/tree/b0277d17dedca1dc9b3674a06591f98da6f05913/core); no ROM required. From the project root:

```sh
make -C optimization -j4 all test cpu trace benchmark-test physics-test renderer-test CEMU="$CEMU"
cd optimization
diff -u results/codegen.csv build/codegen.csv
diff -u results/agon-repro.csv build/agon-repro.csv
diff -u results/cpu.csv build/cpu.csv
```

See [HANDOVER](../HANDOVER.md#validation) for the remaining game tests and [CODEGEN](CODEGEN.md) for the optional second compiler. From `optimization/`, optional [Fab Agon Emulator 1.2.6](https://github.com/tomm/fab-agon-emulator/releases/tag/1.2.6) checks with `fab` set to its extracted directory:

```sh
python3 -B cli.py --autoexec --emu "$fab/agon-cli-emulator -u --mos $fab/firmware/mos_console8.bin" bin/hit-Oz.bin bin/hit-O2.bin
python3 -B cli.py --emu "$fab/agon-cli-emulator -u --mos $fab/firmware/mos_quark.bin" bin/hit-*.bin
```

The CLI substitutes a simplified VDP and may report unsupported graphics packets. `-u` removes the speed limit. If early serial input is lost, wait for the MOS prompt before `LOAD` and `RUN`. Use the graphical emulator or hardware to inspect the screen.
