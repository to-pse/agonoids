# Benchmarks and reference prototypes

These standalone experiments characterize video modes, rendering throughput, timing and gameplay architecture. They are not automated regression tests or descriptions of the release game.

- `basic/`: BBC BASIC video, rendering and timing experiments.
- `native/`: standalone eZ80 C experiments and reference prototype specifications.

Run BASIC programs separately on the target. For native experiments, use a separate scratch project with the reference agondev toolchain and a single benchmark source as `src/main.c`. Build with the standard agondev Makefile; include any required support modules. Do not overwrite the game source.

Record hardware, MOS/VDP versions, mode, workload and elapsed wall time. See [HANDOVER.md](../HANDOVER.md) for empirical results, timer calibration and the distinction between submission and display rates.
