# Third-party notices — AGONOIDS 0.3.0

**AGONOIDS statically links a modified LGPL v3 AgonDev runtime supplied
by AGONRUNTIME-ADDON.** It also includes selected AGONVEC modules.
Copyright (C) 2026 Tobias Erichsen (game). Provided without warranty.
Retain the individual copyright, modification and license notices.

## AGONVEC 0.1.11

Source: `agonvec`, commit `ab162d8daf3f5a352b2d13fb5aa0f38930044632`.
Copyright (C) 2026 agonvec contributors. GNU GPL version 3 or later.
Includes work from AGONOIDS and AGONZONE, Copyright (C) 2026 Tobias
Erichsen. See the library's README, source notices and `mk/agonvec.mk`.

## AGONRUNTIME-ADDON 0.1.5

Source: `agonruntime-addon`, commit `71159035580185212f9bd44f477ffda9bfe3a6d6`.
The Addon's README maps files to their origins, terms and changes.
`runtime.mk` and `sources.mk` build the selected runtime from source.
The installed SDK supplies tools, not the linked archive.

The LGPL v3 subset is based on AgonDev v0.23, derived from AgDev and
CEdev. The Addon retains the SDK's individual source notices.

- https://github.com/AgonPlatform/agondev/tree/43b66c104c5b99a3048a4905f6dd8c8e1f8d2af3
- https://github.com/AgonPlatform/agondev/issues/59#issuecomment-7671949799
- https://github.com/pcawte/AgDev
- https://github.com/CE-Programming/toolchain

Changes by Tobias Erichsen, 2026-12-21: heap-free startup, bounded exit
handling and redirection cleanup, GPIO include changes and reduced
`errno.h`. Additional FatFS, keyboard and division bridges selected
2026-12-22 are from the same SDK revision.

Paul Cawte's `crt0.src` adapts CE startup and Dean Belfield's `init.asm`
(2023) from the Agon BBC BASIC ADL port. The startup is modified as
described above. Preserve the zlib notice, Copyright (c) 1984–2000
R.T. Russell, in `LICENSES/Zlib-agon-bbc-basic-adl.txt`.
https://github.com/breakintoprogram/agon-bbc-basic-adl

Independent Addon contributions, Copyright (c) 2026 Tobias Erichsen,
MIT: static exit handling, `close_redirect` (only that helper in
`arg_processing.c`), joystick port constants, `__setflag`, IY indirect
calls, integer formatting, local rules and the `rt_ffs_write` wrapper
and header. The latter wrapper is linked only in Development for CSV.
Score storage uses the SDK-derived FatFS bridges in both profiles.
The game's standalone `tests/setflag/` regression sources and build
files are also MIT, Copyright (c) 2026 Tobias Erichsen.

## Sources, terms and relinking

Supply matching game, AGONVEC and Addon source archives, including all
changes and build and installation materials, alongside the binary ZIP
with equivalent access at no additional charge. See its `README.txt`
and `SOURCES.sha256` for exact revisions and checksums. `RELINK.md`
explains how to rebuild, replace the runtime and install the result.
Modification and reverse engineering for debugging such changes are
permitted. The external development tools are not distributed here.

Full texts: `LICENSE` (GPL v3; `LICENSES/GPL-3.0.txt` in the ZIP),
`LICENSES/LGPL-3.0.txt`, `LICENSES/MIT.txt` and
`LICENSES/Zlib-agon-bbc-basic-adl.txt`.
