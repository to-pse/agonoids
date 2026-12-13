# Manual smoke tests

The release uses manual regression checks; no automated test suite is included. Run on both emulator and real Console8 where practical.

- Build and launch; verify title version, both joystick ports and highscore screen.
- Check rotation, thrust, fire, hyperspace, death and game over. Verify title credits, vector text alignment and reserve-life icons.
- Check UFO aim spread, asteroid fragmentation by UFO collisions and enemy shots, and no score award for enemy-caused destruction.
- Check background pulse, thrust and other effects, including sound disabled and exit.
- Check highscore persistence, backup recovery, initials selection and diagnostics on/off. Verify gameplay overrides do not save highscores.

Record results and target versions; see ../benchmarks/ for performance experiments.

- Keyboard only: start with Space, hold Up + Left/Right + Space simultaneously, release each independently, test Down edge and cooldown, enter initials with arrows and Space, exit with Escape. Repeat on emulator and hardware. Verify both joystick ports still work.
