# Changelog

## 0.3.0

- Press Fire 2 on the active joystick to jump to hyperspace. Fire 2, joystick Down and cursor Down share one trigger and cooldown.
- Use `--no-hyperspace-down` or `SET AgonVec$HyperspaceDown off` to turn without jumping when pulling back diagonally. `--hyperspace-down` restores the default for one run. Fire 2 and cursor Down still work unless hyperspace is disabled entirely.
- Build the Release ZIP from the game and pinned library source archives. Include source checksums, the linked runtime member list and [relinking instructions](RELINK.md).

Upgrading from 0.2.1? The [0.2.2 changes](#022) below also apply, including widescreen support, attract mode and high-score migration. Back up your scores before switching versions: 0.2.1 cannot read the new format.

## 0.2.2

- Integrate AGONVEC 0.1.11 and AGONRUNTIME-ADDON 0.1.5 with separate Release and Development builds.
- Support 4:3 and 16:9 displays and read legacy high scores before saving in the shared AGONVEC format.
- Seed manual games on the first start input. Explicit seeds and benchmark profiles remain reproducible with the new two-word generator.
- Cycle through the title, high scores and a silent autopilot demo. Press Fire 1 or Space in any phase to start a fresh game.
- Add named benchmark profiles and CSV export to Development.

## 0.2.1

- Use ADL collision checks, bounded native 24-bit physics arithmetic and faster Q8 rendering while preserving the game-state layout.
- Add reproducible fixed-tick benchmarks, Console8 measurements and linked-game state and rendering regressions. See the [performance summary](optimization/STATUS.md).
- Center the dots in `.`, `!`, `?` and `:` at all four vector-font sizes, including large highscore initials. Add matching comma and semicolon glyphs.

## 0.2.0

- Add experimental EVADE, FIRE and FULL autopilot modes, A cycling and --auto selection.
- Add FAST, RELAXED and SLOW autopilot timing profiles, T cycle and --auto-timing selection.
- Highlight the newly inserted highscore row in red for its first table visit.
- Slow RELAXED planning to 3 Hz and pulse steering at half rate with a 20-tick reversal lock and emergency override.
- Add continuous command-line auto play with complete startup option restoration on restart.
- Add D key to toggle diagnostics at runtime.
- Suppress highscore entry for any game using automation.
- Replace the signed-comparison helper with an independently developed MIT-licensed 12-byte implementation; license its project-owned regression tests under MIT.
- Validate revision 003 with 499 regression cases on emulator and Console8; confirm identical helper objects in game and test.
- Review 106 linked runtime members, including the sole new member `bshru.o`; no known Zilog objects or nanoprintf linked.
- Include the MIT license in binary release packaging.

## 0.1.1

- Replace startup floating-point geometry and direction calculations with generated integer tables.
- Add offline geometry generator and verification command.
- Replace printf-family calls with bounded integer text formatting.
- Supply a local signed-comparison helper without changing game physics.
- Add signed-comparison regression tests (499 cases passed in emulator).
- Reduce binary size from 42,340 to 34,790 bytes.
- Remove identified Zilog copyright-marked runtime objects and nanoprintf from the linked binary.
- Add binary release packaging, SHA-256 checksum and third-party license notices.
- Test gameplay in the emulator and on Console8.

## 0.1.0

- Initial public source release.
