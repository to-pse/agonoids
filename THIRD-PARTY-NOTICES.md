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
  subject to the outstanding third-party provenance review below.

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

For redistribution, AGONOIDS selects the 0BSD license.
The original license text and copyright notice are provided
in LICENSES/0BSD-nanoprintf.txt.

## Gamma function implementations

The AgonDev runtime includes lgamma and tgamma implementations
identified as public domain in their source files.

The original source comments and references are preserved
in the corresponding runtime source.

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

Public distribution of precompiled AGONOIDS binaries
remains pending completion of the third-party licensing
review.

Binary distributions will include the applicable license
texts and copyright notices. Corresponding application
and runtime source code, including the build files needed
to rebuild and relink the application, will be provided.

## Development tools

The compiler, assembler, linker and other development
tools bundled with AgonDev are subject to their own
respective licenses.

These development tools are not distributed as part of
AGONOIDS.
