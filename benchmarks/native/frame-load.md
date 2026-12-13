# Frame-load benchmark

Standalone mode 129 benchmark with four synthetic workloads, 200 frames each. Build in a scratch project using the standard Makefile. Measure wall time with a stopwatch from START to STOP (6000 MOS ticks). A duration of 50 seconds implies 120 ticks/s; 60 seconds implies 100 ticks/s. Calibrated submission rate = nominal FPS × 60 / measured seconds.

Fence at interval boundaries; this is not proof of scanout. Ships and flames use 64 angles each; rocks use fixed outlines. Synthetic deterministic positions, no physics. Palette uses custom RGB via VDU 19. Standard firmware is sufficient. See [HANDOVER.md](../../HANDOVER.md) for measured results.
