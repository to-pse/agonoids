# Independent development of __setflag

This is the development history of the MIT helper formerly in AGONOIDS
[`src/setflag.asm` at 0.2.1](https://github.com/to-pse/agonoids/blob/f522c6742967d1fc2c72f6b68aa1135d8471c6b7/src/setflag.asm).
Current builds link `agonruntime-addon/src/setflag.asm` directly through
the Addon's `runtime.mk`. The standalone test copies it into
`tests/setflag/src/` at build time. That copy is not a game source.
The project-owned regression test sources and build files in
`tests/setflag/` are also MIT. The game remains GPL-3.0-or-later.

## Process

An earlier project helper was developed after inspecting an upstream implementation. It is not claimed to be clean-room code. A separate LLM session was subsequently given a functional specification: S_out = S_in XOR P/V_in, preserve other documented flags, accumulator, general registers and stack balance, eZ80 ADL ABI, no external dependencies or writable static storage. It was instructed not to consult existing implementations and had no target toolchain. The first candidate used a stack-memory XOR mask. After it passed the existing 499-case regression suite, feedback requested smaller/faster code, possible early return, and reconsideration of documented stack semantics, without providing the earlier code. The second candidate uses BC and an early return.
