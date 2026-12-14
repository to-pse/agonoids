# Changelog

## 0.2.0 (in development)

- Add experimental automatic aiming and firing, A toggle and --auto=fire.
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
