# Regression tests

The project includes host-side C tests for autopilot and text formatting, and a target-side [setflag regression suite](setflag/README.md). Manual gameplay checks remain necessary. Run on both emulator and real Console8 where practical.

Collision: `make -C optimization test` runs the host sweep. `make -C optimization cpu trace CEMU=/path/to/CEmu/core` verifies the linked eZ80 kernels and compares seeded game states and rendering commands across all three implementations. See [build, runtime review and hardware A/B procedure](../optimization/GAME.md).

Benchmark: `make -C optimization benchmark-test CEMU=/path/to/CEmu/core` builds Development for REF, ADL and COMBO and checks both 3,600-tick scenarios, catch-up, clock wrap, ESC, game over, the final state hash, frame submissions and the result page. On hardware follow the [benchmark protocol](../optimization/BENCHMARK.md).

High scores: `make -C optimization highscore-test CEMU=/path/to/CEmu/core` drives the linked ADL game through GAME OVER, initials and SCORES. The CPU test supplies keyboard and joystick samples and a RAM-backed FatFS fixture. For manual checks use copies on a test SD card; see [file migration](../README.md#high-scores-in-this-source-build).

VDP: `make -C optimization vdp-test CEMU=/path/to/CEmu/core` executes the linked transport and graphics wrappers. It captures the actual MOS blocks and supplies synthetic point replies, late replies and a stalled clock to exercise both fences and cleanup.

Physics: `make -C optimization physics-test CEMU=/path/to/CEmu/core` compares [BASE and NATIVE24](../optimization/NATIVE24.md) at every tick and tests wrapping, damping, UFO motion and targeting. The build needs local commits `fd6c816` and `66e08e1`.

Renderer: run `make -C optimization renderer-test CEMU=/path/to/CEmu/core` in the frozen SDK checkout `f522c674`. Its [Stage 2/3 comparison](../optimization/RENDERER.md) requires the original binary and SDK maps, plus commits `66e08e1` and `6b7fb32`.

## Manual smoke tests

- Build `make`, `make BUILD=development`, then `make BUILD=release` without cleaning. Check `--version` and `--help` separately. Only Development accepts `--benchmark`, `--benchmark=w10`, `--benchmark=3600` or `--benchmark --benchmark-steps=9`. Both builds reject `--benchmark-steps=9` alone and `--benchmark=9 --benchmark=w1`.
- Build and launch; verify title version, both joystick ports and highscore screen.
- Check rotation, thrust, fire, hyperspace, death and game over. Verify title credits, vector text alignment and reserve-life icons.
- On each joystick port, start with Fire 1. Compare pulling back with Fire 2 for hyperspace. Hold either through cooldown and switch without releasing both: no second jump. Release both, then press again. Fire 2 on the other port, in attract mode or in the initials editor must do nothing.
- Repeat with `--no-hyperspace-down`: down-left and down-right must only rotate. Hold Down and jump with Fire 2 or cursor Down. Down must still edit initials. On MOS 3+, check `SET AgonVec$HyperspaceDown off` and override with `--hyperspace-down`; restore with `UNSET AgonVec$HyperspaceDown`.
- Check UFO aim spread, asteroid fragmentation by UFO collisions and enemy shots, and no score award for enemy-caused destruction.
- Check background pulse, thrust and other effects, including sound disabled and exit.
- Check highscore persistence, backup recovery, initials selection and diagnostics on/off. Verify gameplay overrides do not save highscores.

Record results and target versions; see ../benchmarks/ for performance experiments.

- Keyboard only: start with Space, hold Up + Left/Right + Space simultaneously, release each independently, test Down edge and cooldown, enter initials with arrows and Space, exit with Escape. Repeat on emulator and hardware. Verify both joystick ports still work.

- Continuous auto: start with `--auto=full --auto-timing=fast --diag --seed=123 --lives=1`; verify immediate PLAY, toggle A/T/D, then lose the last life. After 120 GAMEOVER ticks verify original mode, timing, diagnostics, lives and seed restored; no initials screen. Repeat without seed, with `--auto=off`, and with normal manual startup. Hold D across multiple ticks and across restart; verify one toggle per press, fresh FPS sampling and no residual overlay. Escape exits continuous play.

- SLOW: verify T cycles all three profiles, default RELAXED, CLI slow and restoration after auto restart. Check 2 Hz planning, slower turns and shot cooldown.
- Highscore: confirm initials or allow timeout; verify only the inserted row is red, including on SD save failure. Leave the table by timeout or starting a game; verify later table visits are white. AUTO games must not insert or highlight a score.
