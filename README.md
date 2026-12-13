# AGONOIDS 0.1.0

Original vector arcade space game for Agon Console8. Native eZ80 C, existing VDP firmware, Atari joystick and keyboard controls.

## Screenshots

Screenshots captured in the Fab Agon Emulator at the native 640 × 480 game resolution.

![AGONOIDS title screen](screenshots/agonoids_start.png)

| Gameplay | High scores |
| :---: | :---: |
| ![AGONOIDS gameplay](screenshots/agonoids_play.png) | ![AGONOIDS high scores](screenshots/agonoids_highscore.png) |

## Build and play

Build with agondev 0.23: `make`. Copy `bin/agonoids.bin` to SD; load and run from MOS. Left/right rotate, up thrust, fire shoots, down hyperspace. Escape exits. Fire on either joystick selects that port; arrow keys and Space also support keyboard-only play. Space starts the game and confirms highscore initials. See `--help` for options and `--diag` for optional raster diagnostics.

## Features

- Double-buffered 640×480 vector-style graphics, custom vector font and drifting title-screen asteroids.
- Persistent high scores with three-character initials.
- Two UFO sizes; UFOs and their projectiles can destroy asteroids without awarding player points. Small UFO aim spread decreases with wave number.
- Dynamic background pulse (110/146 Hz triangle, channel 9), thrust and arcade sound effects.
- Shared version definition in `include/version.h` for title screen and CLI.

## Release and development

0.1.0 is the first public source-only release, using Semantic Versioning. Console8 gameplay smoke-test evidence is available; full regression of the exact release build and dedicated emulator keyboard validation remain outstanding. Local multiplayer is the next planned feature milestone (0.2.0).

See [HANDOVER.md](HANDOVER.md) for architecture, hardware, empirical benchmarks and next steps, [benchmarks](benchmarks/README.md) for reproducible experiments and [manual tests](tests/README.md) for regression checks.

## Development credits

AGONOIDS was developed by Tobias Erichsen in close collaboration with ChatGPT, exploring the capabilities of large language models (LLMs) in retro game development, software engineering, performance optimization, and technical documentation.

AGONOIDS is an independent open-source project and is not affiliated with or endorsed by OpenAI.

## License

Copyright (C) 2026 Tobias Erichsen.

AGONOIDS project-authored source code, build files, benchmarks, tests and documentation are licensed under the GNU General Public License, version 3 or (at your option) any later version (GPL-3.0-or-later). See [LICENSE](LICENSE). This program is distributed without any warranty, to the extent permitted by applicable law.

Third-party components retain their own licenses. The AgonDev maintainer has confirmed LGPL-3.0 licensing for the runtime, subject to the outstanding third-party provenance review. See [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) and [LICENSES](LICENSES/) for details.

### Binary distribution

AGONOIDS is currently distributed in source code form only. Binary distribution is being prepared and remains pending clarification of the redistribution permissions for Zilog-derived runtime components and completion of the corresponding-source and relinking preparations.

Users can build AGONOIDS themselves using agondev v0.23 and the build instructions provided above.
