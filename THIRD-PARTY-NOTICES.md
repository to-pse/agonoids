# Third-party notices

AGONOIDS is built with agondev v0.23 and statically linked
against its runtime library, libagon.a.

Third-party components retain their respective licenses
and copyright notices.

## AgonDev runtime

- Project: https://github.com/AgonPlatform/agondev
- Version: v0.23
- Annotated tag object: `6d22823679b8d0efadc62e47b75fa669fd8ace0b`
- Source commit: `43b66c104c5b99a3048a4905f6dd8c8e1f8d2af3`
- License: LGPL-3.0, as confirmed by the AgonDev maintainer,
  with the provenance qualifications below.

The runtime is derived from AgDev and CEDev, with additional
AgonDev-specific implementations and modifications.

Upstream projects:

- https://github.com/pcawte/AgDev
- https://github.com/CE-Programming/toolchain

The LGPL-3.0 license text is provided in
LICENSES/LGPL-3.0.txt.

## Startup code

`crt0.src` by Paul Cawte adapts CE Toolchain startup code and
parts of Dean Belfield's `init.asm` (2023). The latter is
released under zlib terms, as stated in the upstream README.
The original notice (Copyright (c) 1984-2000 R.T. Russell)
is preserved in LICENSES/Zlib-agon-bbc-basic-adl.txt.

https://github.com/breakintoprogram/agon-bbc-basic-adl

## Excluded runtime components

Several AgonDev runtime source files retain original copyright
notices from Zilog, Inc., dating from 1987 to 2008.

Their licensing provenance and redistribution permissions
have not been conclusively established.

The AGONOIDS 0.2.0 linker-map review found no known Zilog
copyright-marked objects or nanoprintf among 106 runtime archive members.
The sole added member compared with 0.1.1, bshru.o, was reviewed
against CEDev source and history.
The 0.2.1 release map contains exactly the same 106 members as 0.2.0.
The local 12-byte `__setflag` replaces the runtime helper in both versions.
This is not a comprehensive provenance audit.

## MIT-licensed project component

The independently developed `src/setflag.asm` and project-owned
regression test files in `tests/setflag/` are licensed under MIT.
Copyright (c) 2026 Tobias Erichsen. See LICENSES/MIT.txt and CLEANROOM.md.

## Binary distribution

Binary distributions include applicable license texts and notices.
Corresponding application source and build files for the 0.2.2 release:
https://github.com/to-pse/agonoids/tree/v0.2.2

Unmodified runtime source and build files are available at
https://github.com/AgonPlatform/agondev/tree/43b66c104c5b99a3048a4905f6dd8c8e1f8d2af3

Recipients may rebuild the runtime and relink the application.
Verify continued availability and completeness of these sources
before publication.

## Development tools

The compiler, assembler, linker and other development
tools bundled with AgonDev are subject to their own
respective licenses.

These development tools are not distributed as part of
AGONOIDS.
