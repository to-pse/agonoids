# AGONOIDS 0.2.2 – engineering handover

## Resume here

Both profiles include Stages 1–3 and the vector-font corrections. They show **0.2.2** on the title screen, `--help` and `--version`. Only Development includes the benchmark. The Console8 measurements below use the archived development builds labeled **0.2.0**, before the punctuation and version changes. Read the [results](optimization/STATUS.md) and [follow-up](optimization/NEXT.md) before changing the baseline.

| Source snapshot | Commit | Console8 AVG display W1 / W10 |
|---|---|---|
| 0.2.0 before benchmark integration | `3e9e8e968854905f44d5b5a6ca50c8e12a6d45d3` | no fixed-tick benchmark |
| 1 · original C collision / default ADL | `fd6c816fd758589a032fdfadadbbc8f6f7ed7cff` | REF 40.8 / 32.4; ADL 45.3 / 36.2 |
| 2 · ADL + NATIVE24 | `66e08e11445eee0c013c2fd658cdaf029713ada7` | 45.3 / 36.4 |
| 3 · ADL + NATIVE24 + RENDER | `6b7fb32480b5751f1a02e388a7b26fce526b5f4c` | 46.2 / 37.2 |

These are submissions, truncated to tenths. Compare each change with **its own** BASE run. Stage 3: 45.499445 → 46.261449 and 36.246530 → 37.245974 submissions/s (+1.67% / +2.76%, one pair each). The CPU model saved 56.25% / 56.65% in `render` and 22.66% / 21.50% in the timed loop. It renders once per tick with synthetic I/O; real hardware can catch up multiple simulation ticks per frame. The difference does not establish a VDP bottleneck.

**Future profiling:** use an uninstrumented 0.2.1 control to separate scheduling, simulation, packet generation, `mos_puts`/UART backpressure and swap/VBLANK. Account for overlap and measurement overhead. Preserve the archived evidence.

## Project scope
Asteroids-inspired vector arcade game for the Heber Agon Console8. Version 0.1.0 is the initial public source baseline. Single-player gameplay supports keyboard and selectable Atari-compatible joystick input. Gameplay and UI use vector graphics, with optional raster diagnostics. The game requires standard VDP firmware. Planned modes include cooperative and competitive local multiplayer.

## Environment and deployment
- Reference build environment: aarch64 Linux (Debian 13.8), Git.
- agondev 0.23 and ez80-none-elf-clang 15.0.7. Makefile includes `$(shell agondev-config --makefile)`, argument processing and exit handler enabled.
- [Build profiles and exact pins](README.md#build-and-play): `make` produces `bin/agonoids.bin`; `make BUILD=development` produces `bin-development/agonoids.bin`. `BUILD` selects the matching AGONVEC 0.1.11 `CONFIG`. Both profiles use automatic audio, resident text, two-word RNG and scorestore, and build their own AGONRUNTIME-ADDON 0.1.5. Development adds `benchmark_csv` and its dependencies. Check `obj-development/meta/manifest.json` against actual inputs, including private headers. Reference MOS load address 0x040000, stack top 0x0B0000; verify against the linker map.
- `resolved_config` holds the startup aspect and platform metadata separately from `GameOptions`. Neither rendering nor the benchmark hash uses it. The CPU model treats the MOS function lookup as unsupported; verify environment reads under MOS.
- Copy the binary to the root of a mounted Console8 SD card and safely eject it. From BASIC use `*BYE`, then MOS `LOAD /agonoids.bin` and `RUN`. Escape exits.
- Reference hardware: MOS 3.0.2 Arthur, VDP 2.16.0 Bistromathics, flash utility 1.10, BBC BASIC V native 24-bit 1.0RC2. Atari-compatible joysticks. Reference video path: OSSC 1.8 firmware 1.12a, AV3 RGBHV to HDMI.
- Reference emulator: Fab Agon Emulator 1.3.0-beta1 on Windows, VDP 2.16.0, MOS 3.2.0 beta1. Copy the binary to its SD-card directory. Timing differs from hardware.

## Architecture
- `src/main.c`: TITLE/SCORES/DEMO/PLAY/GAMEOVER/INITIALS state machine; Q8 fixed-point positions, toroidal wrap and collision, 64 precomputed directions, capped catch-up (8 ticks). Physics uses MOS time / 2, nominally 60 updates/s on calibrated hardware. Extreme stalls can slow simulation through discarded ticks. Two ship slots are allocated; only the first is simulated and rendered.
- `src/hit_adl.asm` is the default collision kernel. `include/hit.h` checks the ADL layout and bounds and provides the combined C fallback. Truncate the signed Q8 **difference** toward zero before toroidal folding; the autopilot uses a different order. `make HIT=ref` selects the original C function, `make HIT=combo` the portable alternative. Both use the current physics and renderer. `make comparison` prepares REF/ADL in `optimization/build/game/` with runtime checks.
- [Stage 2](optimization/NATIVE24.md): bounded signed 24-bit intermediates, unchanged 15-byte `Body` (32-bit Q8 positions at offsets 0/4, 16-bit velocities), 19-byte `Ship`. See [range proofs](optimization/RANGES.md) before changing any limits. The historical benchmark serialized 913 bytes; current `ao_fnv1a32_le915_v2` includes both RNG words.
- [Stage 3](optimization/RENDERER.md): Q8 conversion copies the upper three bytes on little-endian ADL and corrects negative fractions toward zero. It relies on the current four-byte fields. Ship and flame share an origin, reserve icons advance incrementally and size-12 glyph advance is constant. Geometry, packet order, clipping, simulation and buffering are preserved.
- [Fixed-tick benchmark](optimization/BENCHMARK.md): Development adds AGONVEC `benchmark` (including `benchmark_run.h`). `--benchmark` selects `w1`; `--benchmark=w10` selects wave 10. AGONVEC resolves profiles and counts completed updates; AGONOIDS owns the MOS scheduler, submission statistics and hash. Restart before the next simulation tick after game over, no highscore access. Compare both state and command bytes at matching ticks.
- Gameplay object limits: 28 rocks, 4 player shots, 16 particles, 6 enemy shots. Waves, UFOs, hyperspace, optional damping and extra lives every 10000 points.
- `src/options.c`: help/version, diagnostics, damping, sound, UFO, hyperspace and highscore toggles. Seed/start-wave/lives overrides disable highscore saving.

## Input
Left/right rotate, up thrusts, Fire 1 or Space shoots. In PLAY, joystick Down, Fire 2 and cursor Down share the same hyperspace edge and cooldown. `--[no-]hyperspace-down` overrides `AgonVec$HyperspaceDown` (`on` by default). `game_buttons` masks only the selected joystick's Down bit in PLAY before mapping Fire 2 and adding the keyboard. Benchmarks skip this environment setting. `av_mos_input_read` samples the keyboard bitmap and both ports on the simulation tick. Space and both Fire 1 buttons have independent start edges in TITLE, SCORES and DEMO. Fire 1 selects the port (port 1 wins ties); Space keeps the selection. `av_input_gate` blocks held start sources until each is released.

## Rendering and vector font
Mode 129: 640x480, four colours, double buffered. Palette black/grey/white/red. Commands accumulate in a 4096-byte buffer; clear, draw, then VDU 23,0,C3 swap. Reusable VDP buffers: rocks 5000–5008; ships/flames 5010–5137; UFO 5140–5141; HUD ship 5142; glyphs from 5200. Precomputed rock, ship and flame geometry is uploaded at startup.

`src/vectorfont.c` implements a custom stroke font on a 4x6 grid with sizes 12, 20, 32 and 48. Supported characters are uppercase A–Z, digits 0–9, space and punctuation (`.-!?*/:^&,;`). Unsupported characters map to `?`. Glyphs use reusable per-size VDP buffers initialized at startup. `vectorfont_width()` supports text alignment. UI coordinates are top-origin.

The old dot ran from grid column 1 to 2, so at size 48 it spanned x=8…16 instead of centering on x=16. The `.Y` path token now places one pixel (12/20) or a 3×3 square (32/48) on column 2, ending at row Y. `.`, `!` and `?` use row 6; `:` and `;` share rows 2 and 5. Comma and semicolon tails end on the baseline. Their buffers follow the original four banks, preserving existing IDs, spacing and initials selection.

## User interface
Red (logical colour 3): title, title highscore, HIGH SCORES, NEW HIGH SCORE!, GAME OVER, selected initial and marker. White (2): highscore rows, primary prompts and HUD. Grey (1): table headings and secondary labels. HUD reserve count equals lives minus active ship. The title footer displays credits in grey size 12; the shared `AGONOIDS_VERSION` string appears right-aligned with a 12 px margin at y=456. `--help` and `--version` use the same definition in `include/version.h`.

The title animation uses five independent `Body` instances with random positions, 64 possible headings and speeds of 40–120 Q8 units per tick (~9–28 pixels/s at 60 ticks/s). Motion uses fixed-step ticks and toroidal center-coordinate wrapping; contours can clip at screen edges. A separate PRNG seeded from MOS time (nonzero fallback) isolates title animation from gameplay RNG and `--seed`.

### Attract cycle

TITLE (600 steps) → SCORES (600) → DEMO (up to 1,800) → TITLE. These are simulation steps, not rendered frames. `start_demo` saves both gameplay RNG words and the live options. It reuses `newgame`, `play_tick(0)` and `render` with wave 1, three lives, FULL/FAST, seed 123, sound and diagnostics off. `start_prompt` centers the white size-20 FIRE OR SPACE TO START text at y=285 on TITLE and y=398 on SCORES and DEMO. It blinks every 30 steps on TITLE and DEMO and stays visible on SCORES. Demo deaths on the last life bypass GAMEOVER and initials.

`leave_demo` restores the stream and options before manual seeding, and also on timeout, game over and exit. On Esc this restores the audio ownership flag before shutdown. The first manual start folds the MOS poll time only if both restored words are zero and no seed was specified. Direct auto modes and benchmarks bypass the cycle. Test with `make -C optimization attract-test CEMU="$CEMU"`.

## Highscores
`src/highscore.c` uses the three-argument `av_scorestore_load` for ten descending scores with three-character initials. Recovery order: `/agonoids.his`, `/agonoids.bak`, `/agonoids.tmp`. Legacy `AGONOIDS-HIGHSCORES-1` is read on import; regular saves use `AGONVEC-HIGHSCORES-1` with game ID `AGONOIDS`.

The initials alphabet contains 43 characters: uppercase letters, digits, space and `.-!?*&`. Selection wraps in both directions. Table fields are independently centered at x=198, 312, 426 using `vectorfont_width(12, ...)`; headings, occupied rows and empty placeholders share centers. The inserted rank is highlighted red during the first SCORES visit (including RAM-only saves) and cleared on leaving SCORES. Both explicit confirmation and initials timeout use this behavior.

## UFO behavior
Small UFO aim spread: ±8/6/4/3 angle steps at waves 1–3/4–6/7–9/10+. Both UFO sizes and their projectiles can destroy asteroids using shared fragmentation logic. Hull collisions destroy both objects; projectiles are consumed on impact. No player points are awarded. Collision priority: player shots, UFO hull, enemy shots, player ship.

## Audio
`src/sound.c`: channels 0 shot, 1 hit, 2 explosion, 3 extra life. Main owns channels 4 UFO, 5 enemy shot, 6 hyperspace, 7/8 thrust (player 0 active). Thrust uses VIC noise, 110 Hz parameter, volume 22, three-tick fade and immediate mute on death/hyperspace/exit. Long-note duration convention: 65535; verify indefinite behavior on target.

Gameplay bass pulse: channel 9, triangle waveform alternating 110/146 Hz, volume 28, duration 80 ms. Interval 15–60 simulation ticks based on remaining rock mass (4/2/1), with 15 ticks for the last rock. Active only in PLAY and respects `--no-sound`.

## Empirical performance results
BASIC object-complexity benchmark reusable buffers: 24–26 objects with 9 edges ~50 nominal FPS DB, 27–32 ~25; 32 objects with 18 edges ~25. Single buffer ~36–27 nominal. Native object-scaling benchmark dynamic generation similar to precomputed on hardware, fence negligible in that benchmark. Emulator ~25 nominal DB regardless of complexity.

Frame-load benchmark calibration: 6000 MOS ticks took ~50 real seconds on hardware and ~53.9 on emulator. Hardware mode129 ~120 MOS ticks/s (2 per VBLANK), so nominal centisecond FPS ×1.2. The game reports estimated real submission FPS using 120 ticks/s, not measured scanout FPS. The reported game FPS already includes this calibration. Fence flush plus synchronous pixel query is not proof of scanout.

| Frame-load benchmark (2 ships + flames) | Rocks/shots/particles | Lines | Bytes/frame | Real hardware FPS approx |
|---|---|---:|---:|---:|
| Normal | 8/8/0 | 92 | 262 | 60 |
| Increased | 16/12/8 | 160 | 502 | 30 |
| High | 28/16/16 | 244 | 790 | 30 |
| Extreme | 44/24/32 | 388 | 1270 | 20 |

These are synthetic loads, not game object limits. Emulator results not a substitute for real hardware. The interactive prototype reached 60 FPS on hardware. Occasional 25 FPS was reported playable. Mode tests: 1 640x480 four colours; 19 1024x768 four colours; 145 800x600 two colours DB; 16 800x600 four colours; 129 640x480 four colours DB. Some higher modes no physical display despite emulator support. Mode 129 is the reference gameplay mode.

## Diagnostics
`--diag` uses cached raster text (VDU 5, graphics cursor, VDU 4 restore) at the bottom of each back buffer. One snapshot per ~120 MOS ticks. Reports estimated submission FPS, minimum interval FPS, active rocks/shots/particles/UFO/enemy shots and peak gameplay command bytes (including swap, excluding diagnostic/audio traffic). Counts are snapshots, not averages. Diagnostics disabled: no extra timing/reporting. CPU/VDP split and line counts are outside the diagnostic scope; accurate profiling requires finer timing and buffer accounting.

## Validation

The optional optimization lab uses GCC with ASan/UBSan, Python 3, full local history and the pinned [CEmu core](optimization/STATUS.md#reproduction). Set `CEMU` to the absolute `core` directory. The working-tree comparisons select Development. Their historical SDK name filter (`optimization/audit.py`) uses AgonDev sources at `../agondev-license-review` or `AGONDEV_SOURCE` (absolute path). The lab extracts old helpers from reference commits. Neither that checkout nor `optimization/build/stage*/` is an input to the current game or release tool. From the project root:

```sh
make
make BUILD=development
make HIT=ref
make HIT=combo
python3 scripts/generate_geometry.py --check
make -C optimization -j4 all test cpu trace benchmark-test physics-test CEMU="$CEMU"
cc -std=c11 -O2 tests/autopilot-test.c src/autopilot.c -o optimization/build/autopilot-test
optimization/build/autopilot-test
cc -std=c11 -O2 -idirafter ../agonruntime-addon/include tests/textformat-test.c ../agonruntime-addon/src/textformat.c -o optimization/build/textformat-test
optimization/build/textformat-test
./tests/setflag/build.sh
```

For the historical SDK binary and map checks, use a separate checkout of `f522c674` with its standard, REF and COMBO binaries:

```sh
make -C optimization -j4 renderer-test CEMU="$CEMU"
python3 -B optimization/audit.py bin/agonoids.map bin/ago-ref.map bin/ago-combo.map optimization/build/rbase/agonoids.map
cmp bin/agonoids.bin optimization/build/render.bin
```

Stage 3 passed these checks, including 7,200 byte-exact state and VDP packet comparisons against Stage 2, negative Q8/edge and HUD tests, and unchanged 106 runtime members. Standard file: 43,484 bytes, 6,036 mutable static bytes, 194 bytes observed below `render` entry (not a system-wide stack bound). Run the [setflag binary](tests/setflag/README.md) for the 499 target cases; revision 003 passed again in Fab CLI. These tests complement the [manual checklist](tests/README.md); the fixed-tick photos do not verify sound, input or persistence. Earlier Console8 gameplay smoke tests covered keyboard input and UFO collisions.

**Historical reproduction (0.2.1 checkout):** `physics` rebuilds Stage 1 BASE and Stage 2; `renderer` rebuilds Stage 2 BASE and Stage 3 (`6b7fb32`) and compares both with the archived images. It then rebuilds Stage 3 with that checkout's `src/vectorfont.c` and applies the explicit 0.2.1 labels. The 0.2.1 ADL binary must match that `optimization/build/render.bin` byte for byte (43,973 bytes with the punctuation fix). Keep experimental files under ignored `optimization/build/`. Do not replace versioned measurements or expected hashes to make a candidate pass.

| MOS `EXEC /…` scripts (BASE → candidate) | W1, seed 123 | W10, seed 4242 |
|---|---|---|
| [Stage 1](optimization/BENCHMARK.md#stage-1-replay), `optimization/game/` **from `fd6c816`** | `bref1.txt` → `badl1.txt` | `bref10.txt` → `badl10.txt` |
| [Stage 2](optimization/physics/) | `basew1.txt` → `n24w1.txt` | `basew10.txt` → `n24w10.txt` |
| [Stage 3](optimization/renderer/) | `rbase1.txt` → `render1.txt` | `rbase10.txt` → `render10.txt` |

Use the matching binaries and `SHA256SUMS` from the same directory and revision. The 0.2.1 tree's `optimization/game/` has Stage 2 physics. All cases: 3,600 ticks, Mode 129, three lives, FULL/FAST, sound off, UFO/damping/hyperspace on. W1 `10A1CA66`, W10 `1B78125C`, zero game overs. See [Stage 3 counts](optimization/RENDERER.md#console8-results) for window and histogram interpretation.

## Compiler workarounds

AgonDev 0.23 `-Oz` emitted an increment before the load in an early `*p++` benchmark hash loop. Stage 1 used indexed reads, Stage 2 onward explicit field serialization. Keep the independent hash check and tests with different frame schedules. See the [post-increment reproduction recipe and issue draft](optimization/POST-INCREMENT.md). Separately, signed division by powers of two can call general runtime helpers; a negative right shift alone does not truncate toward zero. The [division reproducer](optimization/repro.c) and [optimization request](optimization/ISSUE.md) concern code quality. Neither draft has been submitted upstream.

## Design rationale
- Q8 fixed-point simulation keeps per-tick arithmetic inexpensive on the eZ80. Precomputed direction vectors and resident VDP geometry avoid repeated trigonometry and geometry transmission during gameplay.
- Mode 129 combines double buffering with a four-colour palette and a measured hardware workload budget. Standard MOS/VDP firmware keeps deployment independent of custom firmware.
- Fixed simulation steps separate gameplay speed from submission rate; bounded catch-up limits recovery work after stalls. Separate attract-mode randomness preserves gameplay seed semantics.
- Separate input, audio, font, options and persistence responsibilities where practical; the main state machine coordinates their lifetimes.

## Integer geometry
`include/geometry_tables.h` contains generated int8_t path coordinates and int16_t direction vectors. Regenerate with `python3 scripts/generate_geometry.py`; verify with `--check`. Cardinal directions are exact; other coordinates truncate toward zero. Small differences from the old target floating-point approximation are possible. Buffer IDs, point counts and simulation arithmetic are unchanged. The target build and linker-map comparison succeeded.

## Architectural invariants
- Preserve standard firmware compatibility, the reference mode and top-origin pixel coordinates unless a deliberate architecture decision specifies otherwise.
- Keep simulation timing independent of frame submission; preserve toroidal movement and collision semantics, bounded catch-up and explicit object limits.
- Keep VDP buffer IDs disjoint, initialize and release resident geometry symmetrically, and account for worst-case command lengths against the 4096-byte command buffer before extending rendering.
- Preserve independent input actions, joystick selection, keyboard support, audio shutdown on state transitions and the no-sound option.
- Preserve highscore format and recovery semantics; test compatibility explicitly before altering persistent data. Keep gameplay overrides ineligible for score saving as defined by the options implementation.
- Keep diagnostic overhead optional and distinguish estimated submission rates from measured display rates.

## Development workflow
1. Read the relevant source, this handover and the applicable benchmark or test notes before implementing a feature. Treat the source as authoritative for implementation details.
2. Define scope, expected behavior, resource budgets and acceptance checks. Prefer small, isolated implementation steps.
3. Build with the reference toolchain; run the manual regression checklist on emulator and real hardware where practical. Record target versions, options, results and untested cases.
4. For rendering or timing work, repeat representative benchmarks and compare calibrated submission rates, command sizes and gameplay behavior. Do not infer hardware performance solely from emulator results.
5. Keep this document and relevant reference notes aligned with the current implementation. Keep release history separate from technical reference material and private environment details outside tracked files. Preserve license notices and repeat the runtime review when dependencies change.

## Roadmap
- 0.3.0: cooperative two-player mode; 0.4.0: competitive two-player mode. Use standard firmware; revisit object budgets and separate inputs/sound.
- [Future work](optimization/NEXT.md): profile real CPU/VDP interaction first. Then consider HUD formatting and glyph reuse, or planner arithmetic for automated play. Treat ABI or compiler-level changes as isolated experiments. Gains are unknown.
- Track the PRNG signed-promotion risk and highscore short-write/backup recovery separately as correctness work. Do not mix them into performance comparisons.
- Keep physics timing independent of rendering as far as practical. Central gravity/singularity is outside the planned scope.
- Maintain benchmark sources in `benchmarks/` and distinguish measured from estimated rates.

## Licensing and release workflow

Project-authored material is GPL-3.0-or-later except the MIT-licensed project files in `tests/setflag/`. The game statically links the modified LGPL v3 runtime in AGONRUNTIME-ADDON. See [third-party notices](THIRD-PARTY-NOTICES.md) and [relink instructions](RELINK.md).

Run `./scripts/release.sh` from clean Git checkouts with agondev 0.23, GNU Make, Python 3, Git, tar and sha256sum. The script checks the library HEADs, exports the three revisions, builds Release from the exports and checks the map. In `dist/` it produces the binary ZIP, its checksum and three commit-named source archives. Verify the downloads, source builds, relink, notices and target behavior before distributing all five files together. No tag or network access is required to package them.

The source export omits the historical SDK-linked `.bin` images in `optimization/{bin,game,physics,renderer}/`. Their `SHA256SUMS` and measurements describe the original experiments. Use the corresponding Git checkout for historical binary comparisons.

## Integer-only runtime dependencies

The Addon supplies the bounded integer formatter and direct 12-byte `__setflag` helper. Its other direct objects are `crt0`, `arg_processing` and `static_exit`. The standalone test copies `src/setflag.asm` from the Addon; the test copy is never a game input. See [development history](CLEANROOM.md) and [regression coverage](tests/setflag/README.md).

The 106-member SDK maps belong to 0.2.0/0.2.1. Current ADL links extract 92 (Release) or 94 (Development) of 147 Addon archive members, including `textformat`, `indcall_iy`, `mos_getkbmap` and `bdivu`. Only Development extracts `rt_ffs_write` for CSV. Check both maps after dependency changes.

## Autopilot development modes

OFF/EVADE/FIRE/FULL cycle with A; any activation permanently disqualifies that round from highscores. FIRE retains manual thrust and hyperspace. EVADE and FULL sample relative trajectories at 15-tick intervals up to 90 ticks ahead, replanning every six ticks in FAST or twenty ticks in RELAXED (default). SLOW replans every 30 ticks. T cycles FAST/RELAXED/SLOW during play; --auto-timing=fast|relaxed|slow selects it at startup. Profile changes reset cached plans, not highscore eligibility. Actual automatic shots set the existing ship cooldown to 15 ticks in RELAXED versus 10 in FAST; manual shots retain 10 ticks. FAST steering executes every tick. RELAXED pulses turns on alternate ticks and suppresses opposite turns for 20 ticks after selecting a direction; alignment stops turning immediately. SLOW uses a 30-tick shot cooldown, one turn tick in three and a 30-tick reversal lock. Predicted emergency avoidance bypasses both limits. Emergency detection remains sampled at the planner cadence. They use existing collision radii, integer direction tables and ordinary input bits. FULL prioritizes avoidance over targeting; safe cruising uses a speed threshold. This is a heuristic, not a guaranteed collision-free planner. Target CPU cost and gameplay tuning remain to be measured.

Startup options are snapshotted after parsing. Non-OFF startup auto mode selects continuous play, skipping the title and restarting after 120 GAMEOVER ticks regardless of runtime A changes. Automatic starts restore the complete snapshot before newgame; explicit seeds are reset by newgame, otherwise RNG continues. D toggles diagnostics on a key edge (BBC INKEY -51); cached text and FPS counters reset on toggle and entering PLAY. The renderer clears each back buffer, so disabled diagnostics leave no persistent overlay. Runtime toggles do not change the startup snapshot.
