# Regression tests

The project includes host-side C tests for autopilot and text formatting, and a target-side [setflag regression suite](setflag/README.md). Manual gameplay checks remain necessary. Run on both emulator and real Console8 where practical.

## Manual smoke tests

- Build and launch; verify title version, both joystick ports and highscore screen.
- Check rotation, thrust, fire, hyperspace, death and game over. Verify title credits, vector text alignment and reserve-life icons.
- Check UFO aim spread, asteroid fragmentation by UFO collisions and enemy shots, and no score award for enemy-caused destruction.
- Check background pulse, thrust and other effects, including sound disabled and exit.
- Check highscore persistence, backup recovery, initials selection and diagnostics on/off. Verify gameplay overrides do not save highscores.

Record results and target versions; see ../benchmarks/ for performance experiments.

- Keyboard only: start with Space, hold Up + Left/Right + Space simultaneously, release each independently, test Down edge and cooldown, enter initials with arrows and Space, exit with Escape. Repeat on emulator and hardware. Verify both joystick ports still work.

- Continuous auto: start with `--auto=full --auto-timing=fast --diag --seed=123 --lives=1`; verify immediate PLAY, toggle A/T/D, then lose the last life. After 120 GAMEOVER ticks verify original mode, timing, diagnostics, lives and seed restored; no initials screen. Repeat without seed, with `--auto=off`, and with normal manual startup. Hold D across multiple ticks and across restart; verify one toggle per press, fresh FPS sampling and no residual overlay. Escape exits continuous play.

- SLOW: verify T cycles all three profiles, default RELAXED, CLI slow and restoration after auto restart. Check 2 Hz planning, slower turns and shot cooldown.
- Highscore: confirm initials or allow timeout; verify only the inserted row is red, including on SD save failure. Leave the table by timeout or starting a game; verify later table visits are white. AUTO games must not insert or highlight a score.
