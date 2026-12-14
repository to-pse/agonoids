# Independent development of __setflag

The helper in `src/setflag.asm` is offered under MIT, as are the project-owned regression test sources and build files in `tests/setflag/`. The game remains GPL-3.0-or-later.

## Process

An earlier project helper was developed after inspecting an upstream implementation. It is not claimed to be clean-room code. A separate LLM session was subsequently given a functional specification: S_out = S_in XOR P/V_in, preserve other documented flags, accumulator, general registers and stack balance, eZ80 ADL ABI, no external dependencies or writable static storage. It was instructed not to consult existing implementations and had no target toolchain. The first candidate used a stack-memory XOR mask. After it passed the existing 499-case regression suite, feedback requested smaller/faster code, possible early return, and reconsideration of documented stack semantics, without providing the earlier code. The second candidate uses BC and an early return.
