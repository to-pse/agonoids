# After 0.2.1: questions for future work

[Measurements](STATUS.md) · [Hardware and CPU profile](RENDERER.md) · [Arithmetic bounds](RANGES.md) · [Handover](../HANDOVER.md)

## What limits a real frame?

Stage 3 saved 22.66% / 21.50% of timed loop cycles in the CPU model, yet the single Console8 pairs gained 1.67% / 2.76% in submissions/s. The model submitted 3,600 packets per scenario; the RENDER hardware runs submitted 2,778 / 2,236. Several updates can precede one frame. The figures alone do not identify a CPU or VDP limit.

Before attempting another optimization, measure on the same hardware, firmware, clock and Mode 129. Use both [scenarios](BENCHMARK.md) and an uninstrumented 0.2.1 control. Keep the archived builds intact.

1. Calibrate timer resolution and probe overhead. In [run_benchmark](../src/main.c#L368-L393) measure scheduling and idle time, `play_tick` including catch-up, `render` and `mos_puts` separately. Count updates per submission, packet bytes and long intervals. Aggregate over many frames if needed; avoid live output.
2. Compare transmission time with packet size and drawing work. In a separate lab vary bytes at constant geometry, then VDP work at constant bytes. Distinguish UART transfer time from waiting for queue space. A return from `mos_puts` does not mean drawing has finished.
3. Check `23,0,0xC3` swap, VBLANK and overlap with the next CPU work. The normal fence is before timing. A separate fenced control can reveal sensitivity to lost overlap, not physical scanout. Correlate external UART/video signals if necessary. Do not add overlapping durations.
4. Alternate run order. Report raw counts, histogram, spread and instrumentation cost. Compare hashes, tick states and packets at common ticks. Select one change only after attributing long gaps to computation, transmission or synchronization.

## Candidates if measurements justify them

| Area | Evidence and possible experiment | Preserve and test |
|---|---|---|
| [HUD numbers](../src/textformat.c) | W1/W10: 24.33 / 27.79 million model cycles in `text_uint`, including 16.17 / 18.61 million dividing unsigned 32-bit values by ten. Consider reusing unchanged output. | Full score range, zero padding, wave, lives, EXTRA, restart, diagnostics, 4,096-byte packet cap. Both backbuffers are cleared, so cached commands still need sending. Measure RAM and cycles. |
| [Vector text](../src/vectorfont.c) | Release `vectorfont_append`: 25.23 / 27.23 million model cycles. Geometry is already resident. Profile repeated glyph lookup before adding tables. | All four sizes, fallback, spacing, colors, alignment, IDs and draw order. Compare packets, startup uploads and visual output. Treat a protocol change separately. |
| [Autopilot](../src/autopilot.c) | `aim`, `assess` and `evade_plan` still use wide helpers. Establish the dynamic share for OFF and each active profile before considering narrower arithmetic. | Q8 folding order, signed products, time caps, the 105-tick intermediate, sentinels, tie-breaking, controls and emergency behavior. Compare decisions and seeded state traces. |
| [Body layout](../include/hit.h) | 62 bodies, at most 124 static bytes saved at unchanged packing. No measured speed benefit. | Separate ABI experiment: update assembly, test offsets, strides, `Ship`, pixel loads and assertions. Include negative inactive positions. Compare maps, stack and the original 913-byte state format. |
| [Compiler levels](CODEGEN.md) | The lab compares kernels, not whole `-Os/-O2/-O3` games. The production baseline is `-Oz`. | Separate clean builds, one factor at a time. Check code size, stack, runtime members, regressions and paired hardware runs. |

These are costs and hypotheses, not promised savings.

## Independent follow-up

* **Compiler correctness:** preserve the [post-increment recipe and draft](POST-INCREMENT.md), explicit hash serialization and independent byte checks. **Code quality:** keep the [signed division reproducer](repro.c) and [optimization request](ISSUE.md) separate. Neither issue has been filed. A dedicated compiler-test project could examine these later.
* **Random sequences:** `random16` and `title_random` promote `uint16_t` to signed ADL `int` before `<<8`. At 32,768 and above the result can exceed signed 24 bits before the cast. Capture target sequences before considering unsigned operands. Keep both RNG streams independent and check seeds and hashes.
* **High scores:** short writes and close failures may not be reliably reported. After loading a backup, rotation can replace it with a damaged primary. Test a full SD card, invalid and oversized records, interrupted renames and backup recovery on disposable media. Consider verifying bytes and tracking the last good copy while preserving the format.
* **Gameplay invariants:** record the two muzzle advances plus ordinary shot movement, projectile expiration order, collision versus planner rounding, edge clipping and fragmentation at pool capacity before revisiting behavior. Treat any rule changes separately.
* **Longer-term roadmap:** cooperative and competitive local play are separate efforts. Reassess object budgets, radius assumptions, input and sound channels before increasing player counts.
