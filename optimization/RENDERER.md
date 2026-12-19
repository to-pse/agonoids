# Stage 3: renderer arithmetic

The renderer removes 14 wide division sites without changing simulation, packet order or buffering. The following measurements refer to `6b7fb32480b5751f1a02e388a7b26fce526b5f4c`, **before** the 0.2.1 label and punctuation changes.

## Console8 results

Four individual hardware runs transcribed from result screens. BASE is a fresh run of the [Stage 2](NATIVE24.md) code. Each used Mode 129, `-Oz`, three lives, FULL/FAST, sound off, UFOs, damping and hyperspace on. All completed 3,600 simulation ticks, 59 full windows and zero game overs. The submission rate rose **1.67% / 2.76%** in these pairs. This is not a statistical estimate.

| Metric | BASE W1 | RENDER W1 | BASE W10 | RENDER W10 |
|---|---:|---:|---:|---:|
| Seed | 123 | 123 | 4242 | 4242 |
| Frames | 2,733 | 2,778 | 2,176 | 2,236 |
| MOS ticks | 7,208 | 7,206 | 7,204 | 7,204 |
| Submissions/s from counters | 45.499445 | 46.261449 | 36.246530 | 37.245974 |
| AVG FPS displayed | 45.4 | 46.2 | 36.2 | 37.2 |
| MIN FPS displayed | 18.0 | 19.0 | 22.0 | 22.6 |
| MAX FPS displayed | 61.0 | 61.0 | 60.0 | 60.0 |
| State hash | `10A1CA66` | `10A1CA66` | `1B78125C` | `1B78125C` |

### Submission intervals

| MOS ticks | BASE W1 | RENDER W1 | BASE W10 | RENDER W10 |
|---:|---:|---:|---:|---:|
| 0 | 263 | 264 | 68 | 65 |
| 2 | 1,572 | 1,611 | 906 | 1,002 |
| 4 | 741 | 777 | 955 | 940 |
| 6 | 105 | 82 | 207 | 200 |
| 8 | 31 | 30 | 35 | 25 |
| 10 | 15 | 12 | 5 | 4 |
| 12 | 6 | 2 | 0 | 0 |
| 14 | 0 | 0 | 0 | 0 |
| 16+ | 0 | 0 | 0 | 0 |
| **Total frames** | **2,733** | **2,778** | **2,176** | **2,236** |
| **Weighted MOS ticks** | **7,208** | **7,206** | **7,204** | **7,204** |

All odd bins are zero. Both totals match the counters. Intervals of eight ticks or more fell from 52 to 44 and from 40 to 29. A timestamp follows `mos_puts`, not physical scanout. Two returns may have the same timestamp; 61.0 in a complete window does not imply 61 physical refreshes or a faster simulation. See [timing](BENCHMARK.md#timing-and-interpretation).

## Replay

Check [SHA256SUMS](renderer/SHA256SUMS) and copy both images and the four scripts from [renderer/](renderer/) to the SD root. `*BYE` exits BASIC. Run one command per trial, record the whole `DONE` page and press Escape.

| MOS command | Image / result label | Wave | Seed | Expected hash |
|---|---|---:|---:|---|
| [`EXEC /rbase1.txt`](renderer/rbase1.txt) | `rbase.bin` · `ADL N24 BASE` | 1 | 123 | `10A1CA66` |
| [`EXEC /render1.txt`](renderer/render1.txt) | `render.bin` · `ADL N24 RENDER` | 1 | 123 | `10A1CA66` |
| [`EXEC /rbase10.txt`](renderer/rbase10.txt) | `rbase.bin` · `ADL N24 BASE` | 10 | 4242 | `1B78125C` |
| [`EXEC /render10.txt`](renderer/render10.txt) | `render.bin` · `ADL N24 RENDER` | 10 | 4242 | `1B78125C` |

Both use ADL collisions and NATIVE24. The archived games identify as 0.2.0. For example:

```text
LOAD /render.bin
RUN . --benchmark=3600 --seed=123 --start-wave=1 --lives=3 --auto=full --auto-timing=fast --no-sound
```

## Linked CPU profile

The [model](STATUS.md#cpu-model) advances two MOS ticks per frame. [Host probes](cpu_adapter.c) watch instruction fetches in a RAM copy. [renderer_test.py](renderer_test.py) verifies the ADL CALL opcode, target, return PC and stack. Times include callees. The loop covers the first to last clock read in [run_benchmark](../src/main.c#L368-L393), excluding initialization, final hash and report. The game has no profiling probes.

| Wave | Section, cycles per 3,600 ticks | BASE | RENDER | Reduction |
|---:|---|---:|---:|---:|
| 1 | `vectorfont_append`, 7,200 calls | 36,275,727 | 30,688,527 | 15.40 % |
| 1 | `render` total | 218,635,349 | 95,650,167 | 56.25 % |
| 1 | `play_tick` total | 318,718,034 | 318,718,034 | 0 % |
| 1 | Timed loop | 542,813,297 | 419,828,115 | 22.66 % |
| 10 | `vectorfont_append`, 7,200 calls | 38,658,108 | 33,038,508 | 14.54 % |
| 10 | `render` total | 241,520,463 | 104,689,928 | 56.65 % |
| 10 | `play_tick` total | 389,514,873 | 389,514,873 | 0 % |
| 10 | Timed loop | 636,495,250 | 499,664,715 | 21.50 % |

Mean renderer cost per frame fell from 60,732 to 26,569 and from 67,089 to 29,081 cycles. Both loop differences equal the renderer differences. The model submits every tick; hardware may catch up several updates before a submission. Do not convert CPU percentages to hardware FPS.

### Wide division sites

BASE `main.o`, hexadecimal CALL offsets in `.text`, relocation at +1. Counts per axis and total cycles for each axis.

| Path | X / Y | W1 calls per axis | W1 cycles X / Y | W10 calls per axis | W10 cycles X / Y |
|---|---|---:|---:|---:|---:|
| Rocks | `3844 / 3851` | 28,907 | 27,091,116 / 27,118,458 | 42,308 | 39,662,370 / 39,682,143 |
| Player shots | `3912 / 3922` | 5,297 | 4,966,749 / 4,966,812 | 2,452 | 2,298,420 / 2,299,707 |
| Ship | `39ae / 39bf` | 3,523 | 3,304,566 / 3,304,785 | 3,523 | 3,300,933 / 3,301,902 |
| Flame | `3a00 / 3a11` | 946 | 887,478 / 887,148 | 1,115 | 1,044,642 / 1,044,819 |
| Particles | `3a78 / 3a85` | 17,078 | 16,007,631 / 16,011,561 | 14,196 | 13,305,807 / 13,316,217 |
| UFO | `3b19 / 3b2a` | 507 | 475,179 / 475,962 | 147 | 138,156 / 137,451 |
| Enemy shots | `3b8c / 3b99` | 368 | 344,616 / 345,117 | 71 | 66,435 / 66,519 |

BASE executed 113,252 / 127,624 signed long divisions (31.46 / 35.45 per frame) for 106,187,178 / 119,665,521 cycles, 48.57% / 49.55% of `render`. Included unsigned division cycles: 99,845,066 / 112,518,577. Rocks and particles accounted for 81.21% / 88.55% of calls. RENDER has no static or executed `__ldivs` in `render`; four sites elsewhere in `main.o` remain.

### Implementation choices

Separate `-Oz` experiments with matching hashes, cycles in `render`. Changes after the upper-byte version are cumulative. Register allocation makes the differences order-dependent.

| Variant | W1 | W10 |
|---|---:|---:|
| BASE | 218,635,349 | 241,520,463 |
| Only `(int)q / 256` on the playfield | 166,182,909 | 182,833,419 |
| Upper three bytes plus remainder correction | 113,415,555 | 122,885,069 |
| + incremental reserve positions | 103,660,562 | 113,587,652 |
| + shared ship and flame origin | 103,289,871 | 113,326,904 |
| + narrow rock row offset | 101,237,367 | 110,309,528 |
| + constant size-12 advance = RENDER | 95,650,167 | 104,689,928 |

## Arithmetic

* [Pixel conversion](../src/main.c#L183-L199): little-endian 32-bit Q8 with signed 24-bit `int`. For `q = 256h + r`, `0 ≤ r < 256`, copying bytes 1–3 gives signed `h`. Add one only for negative `h` and nonzero `r` to truncate toward zero. This also handles `INT32_MIN` without negation. A raw shift or narrowing the entire input would fail for some cases. `__builtin_memcpy` becomes a register load. Y begins at offset 5. The flame reuses the ship origin.
* Kinds and variants 0–2 give row offsets 0, 3, 6 and IDs 5000–5008. `mlt bc` replaces a wide multiply helper. `plot` still emits the low 16 bits little-endian. Relative geometry, negative coordinates, clipping, colors and swap are preserved.
* Reserve icon `i` (0–98) starts at (18,30), advances by 14 and wraps at 438, adding 16 to Y. This gives `(18+14×(i mod 30), 30+16×floor(i/30))`, X ≤424 and Y ≤78. The cap and EXTRA remain. BASE made 19,066 / 18,000 direct `__idivu` calls here. The signed `GAME OVER` centering division remains but did not execute in either profile.
* [Font](../src/vectorfont.c): `size*5/6+2` gives 12/18/28/42. The compiler folds size 12; the other slots retain the fallback to 12. Avoiding 7,200 `__idivu` calls saved 3,225,600 cycles per scenario. Score conversion remains 32-bit.

Example rock X, shortened disassembly with relocations:

```asm
; BASE
ld hl,(iy+0)
ld e,(iy+3)
ld bc,0x0100
xor a,a
call __ldivs
; RENDER
ld iy,(iy+1)
lea hl,iy+0
ld bc,0x0000
or a,a
sbc hl,bc
call pe,__setflag
jp p,0x386a      ; nonnegative: skip correction
```

Twelve conditional `__setflag` sites remain after inlining. Direct `__imulu` (40,240 / 53,108 calls), `__idivu` and `__ishl` calls disappear from `render`. Font multiplication calls fell from 64,800 / 68,400 to 50,400 / 54,000 at Stage 3.

## Equivalence and resources

Each gameplay `mos_puts` compares 5,348 mutable `main.o` bytes (`.data` 12, `.bss` 5,336, 47 symbols), including inactive bodies, RNG, planner and command buffer. Packet lengths and bytes including swap `17 00 c3` are checked separately. The report checks configuration, timings, histogram and the independent [913-byte state hash](NATIVE24.md#state-format).

| Wave | States / packets | VDP bytes per build | SHA-256 of both state sequences |
|---:|---:|---:|---|
| 1 | 3,600 / 3,600 | 1,337,508 | `f392272c6a9116587b5d11bd028736cd10441bcc0af337e8d7e7fc045eb83538` |
| 10 | 3,600 / 3,600 | 1,460,544 | `7a5b1ed76a957f070687867ce659228f5c41d4622f6f18d953ed980810f7e549` |

| Bytes | BASE | RENDER | Difference |
|---|---:|---:|---:|
| MOS binary | 43,146 | 43,484 | +338 |
| `.text` | 37,840 | 38,176 | +336 |
| of which `render` | 1,822 | 2,159 | +337 |
| of which `vectorfont_append` | 332 | 331 | −1 |
| `.rodata` | 4,527 | 4,529 | +2 |
| `.data` / `.bss` | 286 / 5,750 | 286 / 5,750 | 0 |
| Image including BSS | 48,896 | 49,234 | +338 |
| Local frames `render` / `vectorfont_append` / `play_tick` | 107 / 19 / 39 | 107 / 18 / 39 | 0 / −1 / 0 |
| Largest observed stack drop below `render` entry | 194 | 194 | 0 |

## Reproduction and release comparison

With [prerequisites](STATUS.md#reproduction), run `make -C optimization renderer-test CEMU="$CEMU"`. The [Makefile](Makefile) verifies the Stage 2 image before changing only `ADL NATIVE24` to `ADL N24 BASE`. It rebuilds and compares the original Stage 3 game against [render.bin](renderer/render.bin) byte for byte. It then substitutes the current vector font and the explicit version labels. The linked release build must match that reconstruction. The profiler now compares BASE against this current game. Use a separate checkout of `6b7fb32` for the historical profile above.

* BASE: `66e08e11445eee0c013c2fd658cdaf029713ada7`, SHA-256 `275969c2ba17e34ac25c0f0005d497d7b590f796d51d8ceac283bdf8c1630d71` before relabeling and `a454d1f568a0c875e7abf4829c18e8d1175a96115552aff8df7b7a3489b69928` after.
* RENDER: SHA-256 `fc9ed6f16835bc2de94c9b86b15b20ca72446eede56bf61edd56e34b5601a653`. Only `main.o` and `vectorfont.o` changed. `git diff --no-ext-diff --no-color --abbrev=7 66e08e1 6b7fb32 -- src/main.c src/vectorfont.c | sha256sum` gives `5dd22e0ae24d29b551fa812280e3c38d4bf0063f3de60934be189c587dff5f99`.
* Release 0.2.1: 43,973 bytes. After the punctuation and space-handling changes, `vectorfont_append` took 25,234,527 / 27,231,708 model cycles; `render` 90,196,167 / 98,883,128; loop 414,374,115 / 493,857,915. The same 7,200 state snapshots and gameplay packets matched, including the above digests. The measured stack drop stayed at 194 bytes. These are model results, not new hardware runs.
* The archived MOS scripts were checked with `--version` on Console8 MOS 2.3.3 and Platform MOS 3.0.2. [Regression coverage](STATUS.md) includes HUD boundaries and negative Q8. All maps use the same 106 runtime members, including no excluded members; the helper is local.

The mismatch between CPU savings and submission gains does not identify a bottleneck. See [future profiling](NEXT.md).
