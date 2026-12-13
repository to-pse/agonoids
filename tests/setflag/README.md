# setflag regression test

Run `./build.sh` here with agondev v0.23. The script copies the current game routine, not a second implementation. Transfer `bin/setflag-test.bin` to the emulator and LOAD/RUN it. Inspect the map for `obj/setflag.o` and ensure `libagon.a(setflag.o)` is absent.

The assembly probe checks A, documented F bits, HL, BC, DE, IX and IY. The two undocumented flag bits are deliberately masked. Successful return also exercises stack balance. Alternate registers and interrupt state are not explicitly checked. The C tests compare volatile signed operands against expectations derived from their sorted unsigned indices. This is a standalone diagnostic, not part of the game binary. The target build and execution must be validated on agondev/eZ80.
