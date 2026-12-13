# Diagnostics and thrust audio

`--diag` displays cached raster diagnostics during gameplay. The report includes estimated frame submission rate, minimum interval rate, object counts and peak gameplay command bytes. It is not a measurement of display scanout.

Thrust audio uses independent channels 7 and 8 (only player 0 is active in single-player mode), VIC noise, a three-tick fade and immediate mute on death, hyperspace or exit. See [HANDOVER.md](HANDOVER.md) for parameters and [manual tests](tests/README.md) for validation.
