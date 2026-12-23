# Fixed-tick game benchmark 01

[Overview](STATUS.md) · [Live diagnostics](GAME.md) · [Stage 2](NATIVE24.md) · [Stage 3](RENDERER.md)

## Run the development build

Run `make BUILD=development` at the project root and copy `bin-development/agonoids.bin` to the SD root. Exit BASIC with `*BYE`. At MOS, run one scenario at a time:

```text
RUNBIN /agonoids.bin --benchmark=w1
RUNBIN /agonoids.bin --benchmark=w10
```

`--benchmark` selects `w1` (wave 1, seed 123); `w10` starts at wave 10 with seed 4242. Both use 3,600 steps, three lives, FULL/FAST, no sound, UFOs, damping and hyperspace enabled. Photograph the whole `DONE` page including the header and histogram, then press Escape. Escape during a run cancels it without a `DONE` page.

`--benchmark-steps=N` requires a profile selection (bare or named). Legacy `--benchmark=N` selects the default with that budget. Both take decimal 1 through 1,000,000 to keep `frames × 1200` in range. A leading digit reserves the argument for the decimal form. Mixing legacy with a profile selection or separate step budget is an error, even for equal budgets. Within one syntax the last selection and last budget win independently. Each budget must be valid; only the final case-sensitive name is resolved. Explicit game settings override defaults in any order:

```text
RUNBIN /agonoids.bin --auto=fire --benchmark=w10 --benchmark-steps=600 --auto-timing=slow --sound
```

`--lives`, `--no-ufo`, `--no-damping` and `--no-hyperspace` also apply. Manual inputs stay neutral, including in `--auto=off` and partially automated modes. Only Escape is read. Live diagnostics, loading scores, initials and saving are disabled even with `--diag` or `--highscore`.

`REFERENCE` means unchanged effective settings. Changes to steps, seed, wave, lives, autopilot, timing, sound, UFOs, damping, hyperspace or effective aspect show `MODIFIED`. Benchmarks skip `AgonVec$Aspect`. Omit the option or use `--aspect=4:3` for the reference layout. `RUNBIN /agonoids.bin --benchmark=w1 --aspect=16:9` enables widescreen vector rendering; DONE and CSV `aspect_config` and `aspect_render` report `16:9`. The W1 state hash stays `A8C05AB5`. Platform/emulator and host OS/architecture are reported separately (`unknown` when unavailable). See the [legacy equivalents](../README.md#fixed-tick-benchmark).

### Reference sequences

| Game | CSV `end_hash_kind` | W1 | W10 | One-life restart case |
|---|---|---|---|---|
| Current (I15a) | `ao_fnv1a32_le915_v2` | `A8C05AB5` | `282BCEED` | `586593F4` (10 game overs) |
| Historical through I14 | `ao_fnv1a32_le913_v1` | `10A1CA66` | `1B78125C` | `EE70E643` (1 game over) |

Both named profiles finish with zero game overs. I15a uses the shared AGONVEC RNG and multiply-high range mapping. The profile settings are unchanged, but object populations and collisions differ. Compare timings within one sequence and hash format. The historical photographs, binaries and measurements below use the original sequence.

`make -C optimization rng-test CEMU="$CEMU"` checks the linked game and title streams, seed limits and restarts. It compares all 3,600 simulation steps and the final state across both aspect ratios with sound on and off. For historical cross-version `font-test`, `audio-test` and `aspect-test` packet comparisons use the matching pre-RNG checkout (`f57a95d`, I14); those tests require the original gameplay and title sequences.

## Benchmark CSV

Development writes a new `/agonoids-bench-v2-NNNNNN.csv` after measurement, starting at `000001`. The default applies to both named and legacy runs. Use at most one export option, only with a benchmark:

```text
RUNBIN /agonoids.bin --benchmark=w10 --benchmark-csv=/messung
RUNBIN /agonoids.bin --benchmark=9 --no-benchmark-csv
```

Use an existing absolute directory, `/` or slash-separated ASCII names containing letters, digits, `_`, `-` and `.`. No trailing dots, empty segments or trailing slash except for `/`. The complete filename must fit 127 bytes. There is no directory creation or fallback. A save error gives exit status 1 independently of the benchmark result. Check `CSV OK` after closing the page; a failed write may leave a fragment which is never overwritten.

Each complete file has a 126-field header and one row (`schema=2`, `row_index=row_count=1`). `*_req` records explicit choices before game rules. Empty fields mean unavailable, including unmeasured byte totals. `end_hash` is decimal; the screen shows hex. Escape during play saves the measured prefix as `ABORTED/USER`. A result-page error can leave `status=OK` with `run_status=ERR`. Only use completed, successful runs for comparisons.

Startup reads the existing platform and host settings and the optional MOS declarations `AgonVec$MOSVersion`, `AgonVec$VDPVersion`, `AgonVec$EmulatorVersion` and `AgonVec$HardwareID`. Supply only known values (ASCII tokens, up to 32 bytes). They do not change simulation or reference status.

For the default ADL build keep `obj-development/meta/manifest.json` and `obj-development/meta/agonoids.bin.json` with the binary. The former describes build inputs and ordered arguments. The latter matches `build_id` to the final named BIN's size and SHA-256. `binary_bytes` and `run_utc` stay empty on target.

The `modules` list in the manifest and in the 768-byte `build_flags` field names the modules requested by the game. The build ID also covers their implicit dependencies through the module manifest, source and header hashes, compiler flags and ordered link inputs. `scorestore` includes the score codec and table; `text_resident` includes the text, metrics and resident drawing modules. `audio` shares the ordered `vdp` transport with graphics.

`make -C optimization audio-test CEMU="$CEMU" I12B=/path/to/I12b` uses the archived regular Development binary, map, `main.o`, `sound.o` and `checks/`. It compares W1 with and without `--sound`, plus a one-life restart. The test checks audio bytes and packet boundaries per simulation step, graphics and CSV results, then covers Esc and transport faults with simulated replies. Playback quality needs a separate listening test.

## Stage 1 replay

For the original C vs ADL comparison extract the matching [game files](game/) **from the Stage 1 commit** into an empty directory. The copies in the 0.2.1 tree already include Stage 2 physics. The scripts without a `b` prefix run the older live diagnostic.

```sh
dest=$(mktemp -d)
git archive fd6c816fd758589a032fdfadadbbc8f6f7ed7cff optimization/game | tar -x -C "$dest"
(cd "$dest/optimization/game" && sha256sum -c SHA256SUMS)
```

Copy `ago-ref.bin`, `ago-adl.bin` and the four `b*.txt` scripts from there to the SD root. Run one command at a time:

| Start wave | Seed | Reference | ADL | Expected `STATE HASH` |
|---:|---:|---|---|---|
| 1 | 123 | [`EXEC /bref1.txt`](game/bref1.txt) | [`EXEC /badl1.txt`](game/badl1.txt) | `10A1CA66` |
| 10 | 4242 | [`EXEC /bref10.txt`](game/bref10.txt) | [`EXEC /badl10.txt`](game/badl10.txt) | `1B78125C` |

Expect 3,600 simulation ticks and zero game overs. Frame counts and time may differ. For future comparisons, alternate the order of at least three pairs per scenario on the same hardware, firmware and clock. Record raw counts and settings, check hashes first and report the median and range of paired rate ratios. Keep emulator runs separate.

## Console8 baseline: Stage 1

Four individual runs on 2026-12-16, `-Oz`, Mode 129, settings as above, 59 complete windows each. **The two wave-10 filenames are swapped.** The header, seed and wave in each [original photo](pics/) determine the column. Filename prefix: `ChatGPT Image Dec 16, 2026, `.

| Metric | REF W1 | ADL W1 | REF W10 | ADL W10 |
|---|---:|---:|---:|---:|
| Photo suffix | `03_44_25 PM_bref1.jpg` | `03_44_31 PM_badl1.jpg` | `03_44_43 PM_badl10.jpg` | `03_44_37 PM_bref10.jpg` |
| Seed | 123 | 123 | 4242 | 4242 |
| AVG FPS | 40.8 | 45.3 | 32.4 | 36.2 |
| MIN FPS | 5.8 | 14.0 | 13.7 | 21.0 |
| MAX FPS | 60.0 | 60.0 | 57.0 | 60.0 |
| Frames | 2,481 | 2,726 | 1,950 | 2,174 |
| MOS ticks | 7,290 | 7,208 | 7,204 | 7,204 |
| Simulation ticks | 3,600 | 3,600 | 3,600 | 3,600 |
| Game overs | 0 | 0 | 0 | 0 |
| State hash | `10A1CA66` | `10A1CA66` | `1B78125C` | `1B78125C` |

### Submission interval histogram

| MOS ticks | REF W1 | ADL W1 | REF W10 | ADL W10 |
|---:|---:|---:|---:|---:|
| 0 | 204 | 243 | 53 | 67 |
| 2 | 1,359 | 1,581 | 660 | 916 |
| 4 | 722 | 754 | 878 | 934 |
| 6 | 110 | 100 | 272 | 215 |
| 8 | 42 | 31 | 69 | 37 |
| 10 | 9 | 12 | 14 | 5 |
| 12 | 7 | 4 | 4 | 0 |
| 14 | 8 | 1 | 0 | 0 |
| 16+ | 20 | 0 | 0 | 0 |
| **Total** | **2,481** | **2,726** | **1,950** | **2,174** |

All odd bins were zero. Counts sum to frames. Weighted totals match elapsed MOS ticks except where the open `16+` bin hides the exact intervals: its 20 frames cost 402 ticks in REF W1, 82 above the lower bound. ADL increased submission rate by 11.13% / 11.49% and reduced intervals ≥8 ticks from 86 to 48 / 87 to 42. The rate ratio is `frames_ADL × ticks_REF / (frames_REF × ticks_ADL)`.

## Timing and interpretation

[run_benchmark](../src/main.c#L421-L448) enters gameplay directly. The timer starts after setup and a successful VDP fence. Every two MOS ticks one normal `play_tick` is due. At most eight updates precede a frame; excess backlog is dropped. The AGONVEC controller gates each update and counts it only after completion. After a game over the next update starts a fresh game with the same options and seed, without the menu delay. A loss on the last tick stays in the final state. Counters span restarts.

Each normal double-buffered gameplay packet contains the HUD and swap. `mos_puts` returns before the timestamp; the VDP may still be busy. Elapsed time ends at the last such timestamp. Unsigned subtraction tolerates timer wrap for runs shorter than 2³² ticks. Histogram bins count intervals between these timestamps, starting at the timer start, including waits, catch-up, rendering and transmission. Bins 0–15 are individual ticks, `16+` includes everything longer. Two returns may have the same timestamp.

`COMPLETE` ends step counting. A rejected frame still invalidates the run and suppresses `DONE`, even after the last step. A rejected results page gives `RESULT_TEXT` without changing the completed measurement. `av_vdp_send` checks its input; `mos_puts` supplies no delivery status. Neither per-frame processing nor visible swaps are confirmed.

Both flush/point fences are outside timing. A setup timeout prevents measurement and export. An exit timeout can occur after export; it aborts shutdown without freeing unconfirmed drawing programs. In either case the game attempts text mode once and returns 2 (`Abort` in the Addon startup).

The [Mode 129 calibration](../HANDOVER.md#empirical-performance-results) measured about 50 seconds per 6,000 MOS ticks on Console8 versus 53.9 on the emulator. Rates here assume 120 ticks/s. To recalibrate, measure a long interval against an independent clock and use `frames × measured_frequency / ticks`. The reported values already include the 120 factor. They measure submissions, not scanout.

[benchmark_frame](../src/benchmark.c) closes a window at the first return after at least 120 ticks. Windows do not overlap and use actual elapsed ticks, including overshoot. AVG uses the entire run. MIN/MAX use complete windows only; if none complete, `SHORT RUN` reports AVG for both. Displayed tenths are `floor(frames × 1200 / ticks)`. Quantization and window boundaries can yield 61.0 without a faster simulation or physical refresh.

## State and overhead

After timing, [state_hash](../src/main.c#L452-L468) computes 32-bit FNV-1a (initial `0x811C9DC5`, prime `16777619`) on 915 little-endian bytes. Compared with the [historical 913-byte format](NATIVE24.md#state-format), the gameplay RNG now contributes two 16-bit words, `x` then `y`, after the two three-byte counters. Score, bonus, lives, wave, mass, end and hyperspace state, ship, body arrays including inactive slots, UFO timers and planner fields follow in the original order. The title stream, time, frame count, rendering, sound and addresses are excluded. See the [post-increment workaround](POST-INCREMENT.md).

Each frame adds one clock read, counter and histogram updates and a window check. Division occurs at window close. In 120 isolated model calls per spacing (2, 4, 10, 16 ticks), regular calls cost 452–454 cycles, up to 1,661 on window closure. This excludes the caller, clock read and real I/O. Live control polling is skipped. Do not subtract a constant cost or combine these results with live photos.

## Regression

`make -C optimization font-test CEMU="$CEMU" I11A=/path/to/i11a` compares the linked Development game with the archived I11a `bin-development/agonoids.{bin,map}`. It verifies all four glyph banks, then translates only known glyph CALL operands when comparing menu, HUD and benchmark packets. The test also compares simulation snapshots, steps per frame, CSV measurements and the complete DONE page. `make -C optimization vdp-test CEMU="$CEMU"` exercises GP and Point failures. These CPU tests simulate MOS replies.

`make -C optimization benchmark-test CEMU="$CEMU"` runs the [linked tests](benchmark_test.py) with [these prerequisites](STATUS.md#reproduction). REF and COMBO submit 3,600 frames, ADL 1,139 under synthetic delays of 2, 4, 8, 2, 18, 6 ticks. These are imposed schedules. Packets match at shared tick numbers; the independently computed hashes agree. Tests cover a single tick, cancellation after three frames, timer wrap, catch-up cap, short last batch, report, histogram and restart (seed 123, wave 10, one life, OFF/SLOW with sound: `586593F4`).

In the original integration check, 47 mutable `main.o` regions matched v0.2.0 by symbol over 1,200 interactive ticks per scenario, including commands and lengths. The historical scripts were also checked with `--version` on Fab CLI Console8 MOS 2.3.3 and Platform MOS 3.0.2. The photos show completed silent runs, not audio shutdown or cancellation.
