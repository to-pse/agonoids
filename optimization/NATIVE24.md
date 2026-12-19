# Stage 2: native 24-bit physics

The default game uses signed ADL `int` for bounded intermediates and keeps the original `Body` layout. Both sides use Stage 1 ADL collisions. The CPU model shows less simulation work; the small hardware differences are single observations.

## Console8 results

Reported counters from four individual runs, AgonDev 0.23 `-Oz`, Mode 129, three lives, FULL/FAST, sound off, UFOs, damping and hyperspace on. Each ran 3,600 simulation ticks and completed 59 windows.

| Metric | BASE W1 | NATIVE24 W1 | BASE W10 | NATIVE24 W10 |
|---|---:|---:|---:|---:|
| Frames | 2,719 | 2,727 | 2,175 | 2,190 |
| MOS ticks | 7,206 | 7,208 | 7,204 | 7,204 |
| AVG FPS | 45.2 | 45.3 | 36.2 | 36.4 |
| MIN FPS | 16.0 | 16.1 | 20.0 | 21.0 |
| MAX FPS | 61.0 | 61.0 | 60.0 | 59.0 |
| Game overs | 0 | 0 | 0 | 0 |
| Seed | 123 | 123 | 4242 | 4242 |
| State hash | `10A1CA66` | `10A1CA66` | `1B78125C` | `1B78125C` |

### Submission intervals

| MOS ticks | BASE W1 | NATIVE24 W1 | BASE W10 | NATIVE24 W10 |
|---:|---:|---:|---:|---:|
| 0 | 239 | 263 | 68 | 74 |
| 2 | 1,579 | 1,545 | 928 | 943 |
| 4 | 755 | 772 | 909 | 901 |
| 6 | 95 | 99 | 230 | 235 |
| 8 | 33 | 28 | 34 | 33 |
| 10 | 11 | 14 | 6 | 4 |
| 12 | 7 | 6 | 0 | 0 |
| 14 | 0 | 0 | 0 | 0 |
| 16+ | 0 | 0 | 0 | 0 |
| **Total** | **2,719** | **2,727** | **2,175** | **2,190** |

All odd bins are zero. Counts and weighted sums match frames and elapsed ticks exactly. Rates based on raw counters rose 0.27% / 0.69%. Intervals of at least eight ticks fell from 51 to 48 and 40 to 37. These pairs cannot establish a statistically significant effect. See the [timing protocol](BENCHMARK.md#timing-and-interpretation).

## Replay

Verify [SHA256SUMS](physics/SHA256SUMS), then copy both binaries and all four text scripts from [physics/](physics/) to the SD root. Exit BASIC with `*BYE`. Run one command at a time; save the full `DONE` page and press Escape. Check for zero game overs, matching settings and the expected hash. For future repetitions alternate the order and compare median paired rates.

| Start wave | Seed | `ADL BASE` | `ADL NATIVE24` | `STATE HASH` |
|---:|---:|---|---|---|
| 1 | 123 | [`EXEC /basew1.txt`](physics/basew1.txt) | [`EXEC /n24w1.txt`](physics/n24w1.txt) | `10A1CA66` |
| 10 | 4242 | [`EXEC /basew10.txt`](physics/basew10.txt) | [`EXEC /n24w10.txt`](physics/n24w10.txt) | `1B78125C` |

## Changes and bounds

BASE is Stage 1 `fd6c816fd758589a032fdfadadbbc8f6f7ed7cff` with its ADL result label changed to `ADL BASE`. Stage 2 is `66e08e11445eee0c013c2fd658cdaf029713ada7`. AgonDev ADL uses 24-bit `int`, 16-bit `int16_t` and 32-bit `long` and `int32_t`. Narrowing **before** arithmetic, including `Q`, `W` and `H`, matters. Narrowing only the result retains wide helpers.

* [Movement](../src/main.c#L84-L98): add signed velocity to normalized Q8 position. An unsigned range test catches negative and high sums; use the signed sum to correct by one span, then zero-extend the normalized value into the 32-bit field. Even full signed 16-bit velocities yield X in [−32,768, 196,606] and Y in [−32,768, 155,646]. Both spans exceed 32,768. Each additional muzzle step wraps separately.
* Waves and hyperspace: `i ≤ 9`, so `(40 + i × 57) × 256 ≤ 141,568`. Convert unsigned `i` before the product. Random destinations reach 163,584 / 122,624. Preserve RNG order.
* [UFO](../src/main.c#L120-L142): retain inactive X exit positions from −1,088 to 164,927. Clamp Y from [4,736, 118,144] to [5,120, 117,760] and reverse on overshoot. For aiming, subtract unfolded positions, divide by 256 toward zero, then form the dot product (magnitude ≤286,208). `INT_MIN` replaces a 32-bit sentinel; strict `>` preserves ties. At spawn `level` causes unsigned arithmetic; AgonDev stores the low 16 bits. A signed cast and separately narrowing initial Y gave no benefit.
* Acceleration is at most 32 per axis, pre-clamp magnitude 1,056; damping uses `m+127 ≤ 1,151`. The compiler already emits `__sdivs` and `__sdivu` respectively. Keep the 16-bit velocities.

[Bounds](RANGES.md) and [assertions](../include/hit.h) cover the 15-byte `Body`, X/Y offsets 0/4 and 19-byte `Ship`. ADL kernel and autopilot objects matched across the pair. REF and COMBO remain selectable.

## Generated code

`ez80-none-elf-objdump -dr` and `ez80-none-elf-nm -S` on linked `main.o`, eZ80-Clang 15.0.7 `-Oz`. Static `r_imm24 __l…` sites, not executed calls. `play_tick` includes `update` and `update_ufo`.

| Function | Bytes BASE → NATIVE24 | Wide sites | Removed calls |
|---|---:|---:|---|
| `move` | 278 → 162 | 8 → 0 | 4 `__ladd`, 2 `__lcmpzero`, 2 `__lcmpu` |
| `play_tick` | 4,467 → 4,277 | 20 → 0 | 4 `__ladd`, 2 `__lsub`, 3 `__lcmps`, 2 `__lcmpu`, 2 `__ldivs`, 2 `__lmulu`, 4 `__lshl`, 1 `__lshrs` |
| `wave` | 169 → 165 | 2 → 0 | 1 `__ladd`, 1 `__lmulu` |

BASE loaded the high position byte, extended velocity and called `__ladd`. NATIVE24 loads three position bytes, extends velocity from 16 bits and uses `add hl,de`. Correction uses `sbc hl,bc`, `jr nc` and `add iy,de`. The fourth position byte is cleared. Two conditional `__setflag` sites remain in `move`. UFO math now uses two `__idivs` and two additional `__imulu` sites in `play_tick`.

Isolated model probes, not additive: `move` without wrap went from 468 to 388 cycles for two signed locals, 322 with unsigned range test and zero extension, 249 with sequential axes avoiding `__frameset0`. Changing only UFO motion gave 12,281 → 12,090 for an active non-firing tick and 10,939 → 10,753 on exit. Targeting alone: 69,047 → 46,751 for a firing small UFO. Hyperspace return: 24,109 → 24,011. Ten-rock wave initialization: 32,953 → 31,156.

## Model and state

Inclusive [model cycles](STATUS.md#cpu-model) over 3,600 ticks per scenario, one submission per update. All 7,200 mutable `main.o` snapshots and gameplay packets matched. See [Stage 3](RENDERER.md#equivalence-and-resources) for the corresponding trace digests.

| Wave | Section | BASE | NATIVE24 | Reduction |
|---:|---|---:|---:|---:|
| 1 | `play_tick` | 331,139,753 | 318,718,034 | 3.75 % |
| 1 | Timed loop | 555,451,031 | 542,813,297 | 2.28 % |
| 10 | `play_tick` | 403,352,934 | 389,514,873 | 3.43 % |
| 10 | Timed loop | 650,549,326 | 636,495,250 | 2.16 % |

### State format

Stage 1 hashed packed ADL ranges. [Stage 2 onward](../src/main.c#L334-L366) serializes the same **913 bytes** directly into FNV-1a, low byte first, without padding or an extra buffer. Signed values are reduced modulo the field width. The [reference hash](benchmark_test.py) reads independent memory ranges. Never substitute native host structure bytes.

### File and RAM

| Bytes | BASE | NATIVE24 | Difference |
|---|---:|---:|---:|
| MOS binary | 42,727 | 43,146 | +419 |
| `.text` | 37,425 | 37,840 | +415 |
| `.rodata` | 4,523 | 4,527 | +4 |
| `.data` | 286 | 286 | 0 |
| `.bss` | 5,750 | 5,750 | 0 |
| Image including BSS | 48,477 | 48,896 | +419 |

The three physics functions save 310 bytes together. Hash helpers grow from 79 to 448 bytes and `main` including the hash caller from 8,818 to 9,172. The result label gains four bytes. Mutable static memory stays at 6,036 bytes.

## Reproduction

With [prerequisites](STATUS.md#reproduction) and both historical commits, run `make -C optimization physics-test CEMU="$CEMU"`. The build verifies the original 42,722-byte Stage 1 image before relabeling and checks both replay images against the archive. `make comparison` instead uses the **current** physics and renderer.

[physics_test.py](physics_test.py) checks 5,625 movements per build against Python modulo, including both seams, corners and extreme velocities. Mean cost in this grid: 498.33 → 246.23 cycles. It checks all 2,049 damping inputs from −1,024 to 1,024 and 30 forced UFO cases. [Standard regressions](STATUS.md#evidence-and-regression-coverage) and runtime audit passed. Historical Fab CLI tests checked the four scripts with `--version` on Console8 MOS 2.3.3 and Platform MOS 3.0.2. The next stage measured a fresh BASE pair.
