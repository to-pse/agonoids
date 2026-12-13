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

## nanoprintf

- Author: Charles Nicholson
- Copyright (C) 2019- by Charles Nicholson
- Project: https://github.com/charlesnicholson/nanoprintf
- License: Unlicense OR 0BSD

This component is not linked into AGONOIDS 0.1.1. For reference, the 0BSD option is documented here.
The original license text and copyright notice are provided
in LICENSES/0BSD-nanoprintf.txt.

## Gamma function implementations

The AgonDev runtime includes lgamma and tgamma implementations
identified as public domain in their source files.

These implementations are not linked into AGONOIDS 0.1.1.

## Startup code

`crt0.src` by Paul Cawte adapts CE Toolchain startup code and
parts of Dean Belfield's `init.asm` (2023). The latter is
released under zlib terms, as stated in the upstream README.
The original notice (Copyright (c) 1984-2000 R.T. Russell)
is preserved in LICENSES/Zlib-agon-bbc-basic-adl.txt.

https://github.com/breakintoprogram/agon-bbc-basic-adl

## Zilog runtime components

Several runtime source files retain original copyright
notices from Zilog, Inc., dating from 1987 to 2008.

These files are primarily located in:

- src/lib/libc
- src/lib/libclang
- src/lib/libm

The original copyright notices must be preserved.

The licensing provenance and redistribution permissions
for these components are currently being clarified.

## Binary distribution

The 0.1.1 linker-map review found no known Zilog copyright-marked
objects among 105 runtime archive members. This is not a
comprehensive provenance audit.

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
