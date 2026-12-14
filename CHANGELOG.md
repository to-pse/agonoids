# Changelog

## 0.2.0 (in development)

- Add experimental EVADE, FIRE and FULL autopilot modes, A cycling and --auto selection.
- Add FAST, RELAXED and SLOW autopilot timing profiles, T cycle and --auto-timing selection.
- Highlight the newly inserted highscore row in red for its first table visit.
- Slow RELAXED planning to 3 Hz and pulse steering at half rate with a 20-tick reversal lock and emergency override.
- Add continuous command-line auto play with complete startup option restoration on restart.
- Add D key to toggle diagnostics at runtime.
- Suppress highscore entry for any game using automation.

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
