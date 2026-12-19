# HIT LAB 01 on Console8 and Fab Agon Emulator

[Hardware results](HARDWARE.md) · [CPU model](STATUS.md#cpu-model) · [Whole-game benchmark](BENCHMARK.md)

This is a collision and arithmetic microbenchmark. Complete Console8 results exist for `-Oz` and `-O2`. Use the following procedure to repeat them or compare other builds.

## Running a trial

1. In `optimization/bin/` verify `sha256sum -c SHA256SUMS`. Copy `hit-Oz.bin`, `hit-Os.bin`, `hit-O2.bin` and `hit-O3.bin` to the SD root. Safely eject. Exit BASIC with `*BYE`.
2. At MOS use `LOAD /hit-Oz.bin`, then `RUN`. Verify `AGONOIDS  HIT LAB  01  -Oz` and `MODE 129`. Wait for `PASS hits=25058  Q8=3x128  incl. ADL`. If a check fails, capture the screen and stop.
3. Press and release Space once. Allow several minutes. Each row has seven measurements. At `DONE. Photo please.` record the entire page including header and bottom rows. Escape returns to MOS.
4. Reload each image before `RUN`. Record hardware, frequency, MOS, VDP, filename and trial order. For repeated measurements alternate order and keep settings fixed. Use at least three repeats per level for a spread.

## Reading the tables

Each cell is **MOS ticks / batches of 128**, with a five-digit batch count. Batch counts vary between cells. Never compare raw ticks alone.

The upper table compares an empty call with identical arguments returning zero, the original two long divisions (`ref`), corrected signed shift (`bias`), delayed Y division (`early`), native 24-bit division (`native`), 24-bit magnitude with logical shift and early X rejection (`combo`) and byte selection with three `MLT` operations (`adl`).

| Profile | X rejected | Y rejected | Outside circle within box | Hits | Purpose |
|---|---:|---:|---:|---:|---|
| field | 118 | 9 | 0 | 1 | Independent positions and typical radii |
| mixed | 64 | 32 | 11 | 21 | Half X misses, quarter Y misses, quarter circle tests |
| xmiss | 128 | 0 | 0 | 0 | Best path for early rejection |
| ymiss | 0 | 128 | 0 | 0 | Both axes without circle test |
| close | 0 | 0 | 28 | 100 | Circle test without wrap |
| seams | 0 | 0 | 40 | 88 | Both axes folded and circle test |

Counts follow logical X then Y after wrapping. `field` is synthetic, not a game trace. It cycles through ten projectile, one ship and one UFO pair, using asteroid radii 28/19/10 plus 0, 8 or 11/22. The final cycle ends at 128 inputs. `close` and `seams` force a long logical path, not necessarily maximum cycles for every input.

The lower table tests division by 256 at 16, 24 and 32 bits: input passthrough, signed and unsigned division, raw signed and logical shifts, bias-corrected shift and sign-restored magnitude. Unsigned probes reuse the bit patterns. Raw shift and unsigned division are not substitutes for signed truncation. See [CPU data](results/cpu.csv) for other divisors and the separate ADL probe.

## Timing and analysis

Driver and kernels are separate translation units without LTO. The driver stays at `-Oz`; assembly, input order and direct calls are fixed. The driver sums results unsigned and stores the checksum in a volatile variable after timing. `getsysvar_time()` brackets the batch loop with unsigned 32-bit subtraction. Discard the 16-batch pilot. Adaptive sizing targets 270 ticks; short trials are discarded. Each valid cell covers one uninterrupted interval ≥240 ticks, at most 65,535 batches, without screen output, input polling or data generation inside it.

For T ticks and B batches, `p = T / (128 × B)` ticks per call. Gross speedup is `p_ref / p_variant` (lower table: `p_sdiv / p_variant`). For a net estimate subtract normalized `p_empty` in the same row. The control has costs too; small or negative results are not exact kernel times. With a separately calibrated clock frequency `f`, microseconds per call are `p × 1,000,000 / f`.

Transcribe each photo into a separate file using the [example](results/console8-Oz.txt). Keep nine labeled rows with seven cells each. From `optimization/`:

```sh
python3 -B measurements.py --model Oz results/console8-Oz.txt
python3 -B measurements.py --model Oz run1.txt run2.txt run3.txt
```

Only combine repeats of the same image. The script validates row coverage, ticks and batch counts and reports minimum, median, maximum, median net times and gross ratios. Pass `--hz` only with independent calibration.

## Emulator

Use the same files in the graphical emulator's SD directory at standard clock, without unlimited CPU or pauses. Record emulator and firmware versions and report separately. The [CLI smoke test](STATUS.md#reproduction) checks startup and self-test, not graphics or speed.
