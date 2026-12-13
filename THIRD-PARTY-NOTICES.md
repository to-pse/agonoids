# Third-party notices

AGONOIDS is built with agondev v0.23 and statically linked
against its runtime library, libagon.a.

Third-party components retain their respective licenses
and copyright notices.

## AgonDev runtime

- Project: https://github.com/AgonPlatform/agondev
- Version: v0.23
- Commit: 6d22823679b8d0efadc62e47b75fa669fd8ace0b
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

The AGONOIDS 0.1.1 linker-map review found no known Zilog
copyright-marked objects among 105 runtime archive members.
This is not a comprehensive provenance audit.

## Binary distribution

Binary distributions include applicable license texts and notices.
Corresponding application source and build files are available at
https://github.com/to-pse/agonoids/tree/v0.1.1

Unmodified runtime source and build files are available at
https://github.com/AgonPlatform/agondev/tree/6d22823679b8d0efadc62e47b75fa669fd8ace0b

Recipients may rebuild the runtime and relink the application.
Verify continued availability and completeness of these sources
before publication.

## Development tools

The compiler, assembler, linker and other development
tools bundled with AgonDev are subject to their own
respective licenses.

These development tools are not distributed as part of
AGONOIDS.
