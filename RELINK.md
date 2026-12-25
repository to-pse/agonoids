# Rebuilding and relinking AGONOIDS 0.2.2

The game statically links the modified LGPL v3 AgonDev runtime in
AGONRUNTIME-ADDON. You may replace or modify the runtime, relink the
game and reverse engineer it to debug those modifications.

## Matching sources

Download all three `.tar.gz` files named in `agonoids-doc/README.txt`
beside the binary ZIP. Each filename contains the full source commit.
Use an empty directory with the extracted `agonoids-doc/` and those
three archives:

```sh
sha256sum -c agonoids-doc/SOURCES.sha256
tar -xzf agonoids-*.tar.gz
tar -xzf agonvec-*.tar.gz
tar -xzf agonruntime-addon-*.tar.gz
cd agonoids
```

Alternatively use clean Git checkouts with the same commits and sibling
directory names. The game's README lists the two library pins. Keep the
complete trees, including `scripts/`, AGONVEC's `mk/` and `tools/`, and
the Addon's `runtime.mk`, `sources.mk`, `linker.conf`, headers and startup.

## Build or substitute the runtime

Install GNU Make, standard Unix tools and the Linux agondev v0.23 SDK
(https://github.com/AgonPlatform/agondev/releases/tag/v0.23). Put its
`bin/` first on `PATH`. Check `agondev-config --prefix` and
`agondev-config --makefile`. For a modified build edit a working copy
of `agonruntime-addon` (keep the compatible 0.1.5 interface and version).
Set `rt` below to that copy. From the game directory:

```sh
rt=../agonruntime-addon
make BUILD=release HIT=adl AGONRUNTIME_ADDON_DIR="$rt" clean
make BUILD=release HIT=adl AGONRUNTIME_ADDON_DIR="$rt"
```

Use `AGONVEC_DIR=/path/to/agonvec` on both commands for a different
location. Clean again when switching trees. The Makefile builds eZ80 ADL
code at `-Oz` (Addon formatter `-O2`) and relinks from source. Inspect
`bin/agonoids.map`: `obj/agonruntime-addon-0.1.5/` supplies the direct
`src/setflag.o`, `startup/crt0.o`, `startup/arg_processing.o`,
`startup/static_exit.o` and `libagon.a`. No SDK archive is needed.
See the Addon's `BUILD.md` for symbol checks and `README.md` for its
source manifest. The ZIP lists the original extracted archive members
in `agonoids-doc/runtime-members.txt`.

For Development install Python 3 and repeat both commands with
`BUILD=development`. Inspect `bin-development/` and
`obj-development/meta/manifest.json`. Plain archives lack Git metadata;
unknown revisions and dirty flags can change the Development build ID and
binary compared with a Git build.

## Install

Copy the chosen `agonoids.bin` to the SD card root. On MOS 3.0 or later
use `LOAD /agonoids.bin` then `RUN`. See the game's README for controls
and high-score compatibility.
