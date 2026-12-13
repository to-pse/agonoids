# Interactive reference prototype

Build in a scratch project with the standard Makefile. Two native joystick ports: left/right rotate, up thrust, fire repeats, Escape exits. Cooperative play, no friendly fire, unlimited respawns and automatic waves. Q8 fixed-point simulation, one step per two MOS ticks, catch-up capped at eight steps. HUD FPS assumes 120 MOS ticks/s on reference Console8 mode 129; emulator timing differs. Counts submitted frames, not independently verified displayed frames.

Limits: 28 rocks, 16 shots, 16 particles. Circle collision approximation, no swept collision, no edge duplicate geometry, no sound or score. Target compilation and hardware validation of this specific prototype are not documented. This prototype is separate from the single-player release game.
