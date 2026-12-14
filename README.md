# AGONOIDS 0.1.1

Original vector arcade space game for Agon Console8. Native eZ80 C, existing VDP firmware, Atari joystick and keyboard controls.

## Screenshots

Screenshots captured in the Fab Agon Emulator at the native 640 × 480 game resolution.

![AGONOIDS title screen](screenshots/agonoids_start.png)

| Gameplay | High scores |
| :---: | :---: |
| ![AGONOIDS gameplay](screenshots/agonoids_play.png) | ![AGONOIDS high scores](screenshots/agonoids_highscore.png) |

## Download and play

Download the binary ZIP from [GitHub Releases](https://github.com/to-pse/agonoids/releases). Extract `agonoids.bin` to the SD card and run `LOAD /agonoids.bin` followed by `RUN` in MOS. Keep the accompanying documentation and license texts.

## Build and play

Build with agondev 0.23: `make`. Copy `bin/agonoids.bin` to SD; load and run from MOS. Left/right rotate, up thrust, fire shoots, down hyperspace. Escape exits. Fire on either joystick selects that port; arrow keys and Space also support keyboard-only play. Space starts the game and confirms highscore initials. See `--help` for options and `--diag` for optional raster diagnostics.

## Features

- Double-buffered 640×480 vector-style graphics, custom vector font and drifting title-screen asteroids.
- Persistent high scores with three-character initials.
- Two UFO sizes; UFOs and their projectiles can destroy asteroids without awarding player points. Small UFO aim spread decreases with wave number.
- Dynamic background pulse (110/146 Hz triangle, channel 9), thrust and arcade sound effects.
- Shared version definition in `include/version.h` for title screen and CLI.

## Release and development

0.1.0 was the first public source-only release, using Semantic Versioning. Version 0.1.1 introduces binary distribution and integer-only runtime dependencies. Gameplay was tested in the emulator and on Console8; exhaustive regression is not claimed. Local multiplayer is the next planned feature milestone (0.2.0).

See [HANDOVER.md](HANDOVER.md) for architecture, hardware, empirical benchmarks and next steps, [benchmarks](benchmarks/README.md) for reproducible experiments and [manual tests](tests/README.md) for regression checks.

## Development credits

AGONOIDS was developed by Tobias Erichsen in close collaboration with ChatGPT, exploring the capabilities of large language models (LLMs) in retro game development, software engineering, performance optimization, and technical documentation.

AGONOIDS is an independent open-source project and is not affiliated with or endorsed by OpenAI.

## License

Copyright (C) 2026 Tobias Erichsen.

AGONOIDS project-authored source code, build files, benchmarks, tests and documentation are licensed under the GNU General Public License, version 3 or (at your option) any later version (GPL-3.0-or-later). See [LICENSE](LICENSE). This program is distributed without any warranty, to the extent permitted by applicable law.

Third-party components retain their own licenses. The AgonDev maintainer has confirmed LGPL-3.0 licensing for the runtime, with the provenance qualifications documented in the notices. See [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) and [LICENSES](LICENSES/) for details.

### Binary distribution

Binary releases include license texts and notices. Corresponding application source and build files are available at the matching release tag; the unmodified runtime source and build files are available at [AgonDev v0.23](https://github.com/AgonPlatform/agondev/tree/v0.23). See the third-party notices for the pinned revision and provenance limitations. Recipients may rebuild the runtime and relink the game against it.

Version 0.1.1 uses precomputed integer geometry and direction tables. Python 3 is only needed to regenerate them (`python3 scripts/generate_geometry.py`); the normal build uses the checked-in header.

Users can build AGONOIDS themselves using agondev v0.23 and the build instructions provided above.

Experimental development mode: `A` toggles automatic aiming and firing during play. `--auto=fire` selects it at startup; thrust and hyperspace remain manual. Any use of automation disqualifies the current game from highscores. The mode is shown only in `--diag`.
