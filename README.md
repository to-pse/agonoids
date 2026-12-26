# AGONOIDS 0.3.0

Original vector arcade space game for Agon Console8. Native eZ80 C, existing VDP firmware, Atari joystick and keyboard controls.

## Screenshots

The title preview renders the 0.2.1 game's VDP commands in software. The gameplay and high-score screenshots are from the Fab Agon Emulator. All three show the native 640 × 480 layout.

![AGONOIDS title screen](screenshots/agonoids_start.png)

| Gameplay | High scores |
| :---: | :---: |
| ![AGONOIDS gameplay](screenshots/agonoids_play.png) | ![AGONOIDS high scores](screenshots/agonoids_highscore.png) |

## Download and play

Find published builds on [GitHub Releases](https://github.com/to-pse/agonoids/releases). Download the binary ZIP and its `.sha256` file. Verify with `sha256sum -c agonoids-0.3.0.zip.sha256` (substitute the downloaded version). Extract `agonoids.bin` to the root of the SD card and run `LOAD /agonoids.bin` followed by `RUN` in MOS. Keep the accompanying documentation and license texts. See [High scores](#high-scores-in-this-source-build) before switching between versions.

## Build and play

Use [AgonDev 0.23](https://github.com/AgonPlatform/agondev/releases/tag/v0.23) with its `bin/` first on `PATH`, GNU Make and these sibling source trees:

| Directory (override) | Version | Git commit |
|---|---|---|
| `../agonvec` (`AGONVEC_DIR`) | 0.1.11 | `ab162d8daf3f5a352b2d13fb5aa0f38930044632` |
| `../agonruntime-addon` (`AGONRUNTIME_ADDON_DIR`) | 0.1.5 | `71159035580185212f9bd44f477ffda9bfe3a6d6` |

Make checks versions. For exact revisions, check `git rev-parse HEAD` and `git status --short` in each library or unpack the [matching source downloads](RELINK.md). Development also requires Python 3 for the build manifest.

| Build | Binary | Objects | Benchmark |
|---|---|---|---|
| `make` or `make BUILD=release` | `bin/agonoids.bin` | `obj/` | No |
| `make BUILD=development` | `bin-development/agonoids.bin` | `obj-development/` | Yes |

Maps are beside the binaries. Switch profiles without cleaning. `make clean` and `make BUILD=development clean` remove the respective output trees. Clean both after changing toolchain or library revisions.

The game reserves VDP IDs 5200–5387 exclusively for its four resident font banks and overwrites their contents. One GP reply per bank confirms command progress at setup and release, not the contents of individual glyphs. The game also waits for a VDP point reply after setup and before freeing drawing programs on exit. On a timeout or unexpected reply it stops, leaves unconfirmed programs alone and attempts to restore text mode and the cursor once. The wait is bounded, but a blocked MOS write itself cannot be interrupted. A fully unresponsive VDP may not display the error.

With sound enabled, the game takes over VDP audio channels 0–9 and checks their setup replies before play. A new effect can interrupt the previous note on the same channel. On exit the game silences the channels, removes their envelopes and sets square waves. Use `--no-sound` to leave the channels untouched.

Copy the chosen binary to SD; load and run from MOS. Left/right rotate, up thrusts and Fire 1 shoots. **Pull back, press Fire 2 or use the Down arrow for hyperspace.** These controls share one trigger and cooldown. Release all enabled controls before jumping again. Escape exits.

Press Fire 1 on either joystick to select that port and start from the title, high scores or demo. Port 1 is the default and wins simultaneous presses. The other joystick is ignored during play. Fire 2 does not start a game, shoot or edit initials. Arrow keys and Space work alongside the selected joystick. Space starts without switching ports, fires and confirms highscore initials. Release the start button or Space before firing. Both profiles include autopilot and `--diag` for optional raster diagnostics. See `--help` for options.

### Joystick Down

Pulling back triggers hyperspace by default, including on one-button joysticks. If you jump accidentally while turning, use `--no-hyperspace-down`. Down-left and down-right then just rotate. Fire 2 and the Down arrow still trigger hyperspace, and joystick Down still works in the initials editor. `--no-hyperspace` disables all jumps, even with `--hyperspace-down`.

```text
RUNBIN /agonoids.bin --no-hyperspace-down
SET AgonVec$HyperspaceDown off
RUNBIN /agonoids.bin --hyperspace-down
```

On MOS 3.0+, `SET AgonVec$HyperspaceDown off` disables the joystick shortcut for subsequent launches. Either command-line switch overrides the MOS setting for that run; the last example turns it back on. Use `SET AgonVec$HyperspaceDown on` or `UNSET AgonVec$HyperspaceDown` to restore the default. Missing or invalid values default to `on`.

### Display aspect

Choose the shape of the **displayed image**. Use `4:3` for a native or pillarboxed 4:3 image and `16:9` when the screen stretches the 640×480 raster to fill a widescreen display. Both modes use the full playfield. Widescreen corrects vector shapes, lettering and spacing without changing movement or collisions.

```text
RUNBIN /agonoids.bin --aspect=4:3
RUNBIN /agonoids.bin --aspect=16:9
```

The command line overrides `AgonVec$Aspect` on MOS 3.0+, then the game defaults to `4:3`. To set a widescreen default, run `SET AgonVec$Aspect 16:9` and start with `RUNBIN /agonoids.bin`. To persist it across boots, put that `SET` line in the active SD startup script (MOS 3 tries `/!boot.obey`, `/autoexec.obey`, then `/autoexec.txt` in order). Remove the line and run `UNSET AgonVec$Aspect` to restore the default.

### High scores in this source build

The game loads the first valid copy from `/agonoids.his`, `/agonoids.bak` and `/agonoids.tmp`, in that order. It reads legacy `AGONOIDS-HIGHSCORES-1` files with LF, CRLF or mixed line endings. Loading alone changes no files.

The next regular save writes `AGONVEC-HIGHSCORES-1` for `AGONOIDS` and keeps the previous valid `.his` byte for byte as `.bak`. A later save can replace that backup. **Older releases, including 0.2.1, cannot read the new format.** Keep a separate copy of the legacy files if you plan to switch back. If saving fails, the new entry stays in memory for the current session.

## Features

- Double-buffered 640×480 vector-style graphics, custom vector font and drifting title-screen asteroids.
- Persistent high scores with three-character initials.
- Two UFO sizes; UFOs and their projectiles can destroy asteroids without awarding player points. Small UFO aim spread decreases with wave number.
- Dynamic background pulse (110/146 Hz triangle, channel 9), thrust and arcade sound effects.
- Shared version definition in `include/version.h` for the title screen, benchmark report, CLI and release package.

## Autopilot and demonstrations

Left alone, the game shows the title for 10 seconds, high scores for 10 seconds and a silent demo for up to 30 seconds. **FIRE OR SPACE TO START** blinks near the bottom of the screen during the demo. The demo uses FULL/FAST, wave 1, three lives and fixed seed 123. A game over or timeout returns to the title. Demo scores never enter the table. Starting from the demo gives you a fresh game with your own settings and random stream.

Press A during gameplay to cycle OFF, EVADE (automatic flight without firing), FIRE (automatic aim and fire, manual thrust and hyperspace), and FULL (combined flight and fire). Any use of automation disqualifies that game from highscores, even if subsequently disabled.

Press T to cycle timing profiles:

| Profile | Planning rate (nominal) | Automatic shot interval | Steering |
| --- | ---: | ---: | --- |
| FAST | 10 Hz | 10 ticks | Every tick |
| RELAXED (default) | 3 Hz | 15 ticks | Every second tick |
| SLOW | 2 Hz | 30 ticks | Every third tick |

Emergency avoidance can bypass steering limits. Press D to toggle diagnostics; the automation mode and timing profile are visible only with diagnostics enabled.

For continuous demonstrations, load the game in MOS and run:

```text
RUN . --auto=full --auto-timing=relaxed
```

A non-OFF startup mode skips the title and restarts automatically after the two-second GAME OVER display. Each restart restores the original command-line options; an explicit seed is reapplied, otherwise the gameplay PRNG continues. Escape exits. Use `--auto=off|evade|fire|full` and `--auto-timing=fast|relaxed|slow` to select startup settings.

Without `--seed`, the first Space or joystick Fire 1 press that starts a game from any attract phase seeds AGONVEC's gameplay generator. The game XORs the two 16-bit halves of the current MOS clock sample. Later games continue the same stream, even after a demo. Timing does not guarantee entropy: different times can produce the same seed. The title animation uses a separate stream, and draws before any user input can be deterministic. A direct `--auto` start skips the attract cycle and still uses 12345 once per launch.

For reproducible games, `--seed=N` accepts 1–65535 and reapplies the seed at each new game. Benchmarks use their fixed profile seeds unless overridden. Replays from builds through I14 use a different random sequence.

## Fixed-tick benchmark

Copy `bin-development/agonoids.bin` to the SD root and choose one MOS command. Release rejects all benchmark options.

| Scenario | Profile | Equivalent legacy run | Expected state hash |
|---|---|---|---|
| Wave 1 | `RUNBIN /agonoids.bin --benchmark=w1` | `RUNBIN /agonoids.bin --benchmark=3600` | `A8C05AB5` |
| Wave 10 | `RUNBIN /agonoids.bin --benchmark=w10` | `RUNBIN /agonoids.bin --benchmark=3600 --seed=4242 --start-wave=10` | `282BCEED` |

These are `ao_fnv1a32_le915_v2` hashes. Historical `ao_fnv1a32_le913_v1` references through I14 are `10A1CA66` (W1) and `1B78125C` (W10).

`--benchmark` selects `w1` (seed 123); `w10` uses seed 4242. Both run 3,600 simulation steps with three lives, FULL/FAST and sound off. Use `--benchmark-steps=N` to change the budget (1–1,000,000). Legacy `--benchmark=N` sets a `w1` budget and cannot be mixed with profile or step options. The legacy wave-10 command therefore shows `w1 MODIFIED` with the same simulation as `w10 REFERENCE`.

Explicit game options override defaults in any order. Live diagnostics and high scores are disabled. Escape cancels a run or closes its results page. Compare hashes for identical settings; the number of submitted frames may differ.

Benchmarks skip `AgonVec$Aspect`. These W1 commands select the reference layout and the widescreen layout (`MODIFIED`), respectively. Both expect `A8C05AB5`.

```text
RUNBIN /agonoids.bin --benchmark=w1 --aspect=4:3
RUNBIN /agonoids.bin --benchmark=w1 --aspect=16:9
```

Development automatically saves one [schema-2 CSV](optimization/BENCHMARK.md#benchmark-csv) per run, starting at `/agonoids-bench-v2-000001.csv`. Add `--benchmark-csv=/messung` to select an existing directory or `--no-benchmark-csv` to skip export. Check the separate benchmark and CSV results at the MOS prompt.

See the [performance summary](optimization/STATUS.md) for all three stages and the [Console8 benchmark protocol](optimization/BENCHMARK.md) for timing and state hashes. The [physics](optimization/NATIVE24.md) and [renderer](optimization/RENDERER.md) comparisons each use the same ADL collision kernel in both games.

## Release and development

Version 0.3.0 adds Fire 2 for hyperspace and lets you disable the joystick Down shortcut. See the [changelog](CHANGELOG.md) for all changes since 0.2.1, including widescreen support, attract mode and the AGONVEC integration.

The historical wave-10 Console8 runs measured the optimizations introduced in 0.2.1. The original C reference with the benchmark submitted 32.48 frames/s; the final optimization stage submitted 37.25. Intervals of at least eight MOS ticks fell from 87 to 29. These are individual runs, not measurements of 0.2.2 or monitor refresh.

Both profiles use AgonDev 0.23 `-Oz`, ADL collisions, native 24-bit physics intermediates and the optimized renderer. Add `HIT=ref` or `HIT=combo` to either build for the C collision variants `ago-ref.bin` and `ago-combo.bin`.

See [HANDOVER.md](HANDOVER.md) for architecture, hardware, empirical benchmarks and next steps, [benchmarks](benchmarks/README.md) for reproducible experiments and [manual tests](tests/README.md) for regression checks.

## Development credits

AGONOIDS was developed by Tobias Erichsen in close collaboration with ChatGPT, exploring the capabilities of large language models (LLMs) in retro game development, software engineering, performance optimization, and technical documentation.

AGONOIDS is an independent open-source project and is not affiliated with or endorsed by OpenAI.

## License

Copyright (C) 2026 Tobias Erichsen.

Except for the MIT-licensed project-owned regression test files in `tests/setflag/`, AGONOIDS project-authored source code, build files, benchmarks, tests and documentation are licensed under the GNU General Public License, version 3 or (at your option) any later version (GPL-3.0-or-later). See [LICENSE](LICENSE). This program is distributed without any warranty, to the extent permitted by applicable law.

The MIT license is in [LICENSES/MIT.txt](LICENSES/MIT.txt); see [CLEANROOM.md](CLEANROOM.md) for the independent development process.

**AGONOIDS includes AGONVEC and statically links the modified LGPL v3 AgonDev runtime supplied by AGONRUNTIME-ADDON.** See [third-party notices](THIRD-PARTY-NOTICES.md) and [license texts](LICENSES/) for component terms and attribution.

### Binary distribution

Distribute the three matching source archives alongside the binary ZIP at no additional charge. The ZIP lists their exact names and checksums. You may modify the runtime, relink the game and reverse engineer it to debug those modifications. See [Rebuilding and relinking](RELINK.md).

The game uses checked-in integer geometry and direction tables. Regenerate them with `python3 scripts/generate_geometry.py`.
