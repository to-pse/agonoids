# Single-player reference prototype

Standalone prototype specification: joystick 1, four shots with 90-tick lifetime and 8 pixels/tick base velocity, wrapping, three rock shapes per size, three lives, score 20/50/100, bonus every 10000, wave growth capped at ten initial rocks, 28 simultaneous rocks, fire to restart after release. Sound uses the agondev VDP audio API on four channels. FPS assumes 60 simulation ticks/s on the reference Console8.

Build in a scratch project with the standard Makefile and required sound support (`src/sound.c`). Native build and hardware validation of this specific prototype are not documented. These parameters describe the prototype, not the release game.
