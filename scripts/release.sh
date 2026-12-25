#!/usr/bin/env bash
# Copyright (C) 2026 Tobias Erichsen
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")/.."
fail() { echo "release: $*" >&2; exit 1; }
for cmd in agondev-config make python3 sha256sum git tar; do
    command -v "$cmd" >/dev/null || fail "Missing tool: $cmd"
done
prefix=$(agondev-config --prefix)
[[ $(basename "$(realpath "$prefix")") == agondev-0.23 ]] || fail 'Expected agondev v0.23 installation'
av=ab162d8daf3f5a352b2d13fb5aa0f38930044632
rt=71159035580185212f9bd44f477ffda9bfe3a6d6
game=$(git rev-parse HEAD)

# Build only from the three exports. Local notes, test copies and previous
# objects cannot supply missing sources or enter the distribution.
mkdir -p dist
stage=$(mktemp -d "$PWD/dist/.release.XXXXXXXX")
trap 'rm -rf "$stage"' EXIT
export_source() {
    local name=$1 repo=$2 pin=$3 file="$1-$3.tar.gz"
    [[ $(git -C "$repo" rev-parse HEAD) == "$pin" ]] || fail "Unexpected $name revision"
    git -C "$repo" diff --quiet HEAD -- || fail "Modified tracked files in $name"
    git -C "$repo" archive --prefix="$name/" --format=tar.gz -o "$stage/$file" "$pin"
    tar -xzf "$stage/$file" -C "$stage"
}
export_source agonoids . "$game"
export_source agonvec "${AGONVEC_DIR:-../agonvec}" "$av"
export_source agonruntime-addon "${AGONRUNTIME_ADDON_DIR:-../agonruntime-addon}" "$rt"
(
    cd "$stage"
    sha256sum *.tar.gz > SOURCES.sha256
    cd agonoids
    make BUILD=release HIT=adl AGONVEC_DIR=../agonvec AGONRUNTIME_ADDON_DIR=../agonruntime-addon
)
cd "$stage"
version=$(sed -nE 's/^#define AGONOIDS_VERSION "([0-9]+\.[0-9]+\.[0-9]+)"$/\1/p' agonoids/include/version.h)
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || fail 'Invalid version header'
archive="agonoids-$version.zip"
python3 - "$version" "$game" "$av" "$rt" <<'PY'
from pathlib import Path
import re, sys, zipfile

v, game, av, rt = sys.argv[1:]
app = Path('agonoids')
binary = app/'bin/agonoids.bin'
link_map = binary.with_suffix('.map').read_text()
runtime = 'obj/agonruntime-addon-0.1.5/'
direct = ['src/setflag.o', 'startup/crt0.o', 'startup/arg_processing.o',
          'startup/static_exit.o', 'libagon.a']
objects = 'hit_adl autopilot options main sound highscore vectorfont'.split()
modules = ('audio cli clock config decimal display font input_adl mos_env mos_lookup '
           'plot resident resident_io rng_adl scorecodec scores scorestore text '
           'text_fields text_resident vdp').split()
expected = ([f'obj/{name}.o' for name in objects] +
            [f'obj/agonvec/{name}.o' for name in modules] +
            [runtime + name for name in direct])
if re.findall(r'^LOAD (\S+)', link_map, re.M) != expected or '_hit_adl' not in link_map:
    sys.exit('Unexpected Release link inputs or ADL kernel')
if not re.search(r'\.text\.__setflag\s+0x\w+\s+0xc\s+' + re.escape(runtime+'src/setflag.o') + r'\s', link_map):
    sys.exit('Expected the direct 12-byte Addon setflag helper')
members = set(re.findall(re.escape(runtime+'libagon.a') + r'\(([^)]+)\)', link_map))
required = {'textformat.o', 'indcall_iy.o', 'mos_getkbmap.o', 'bdivu.o', 'ffs_fwrite.o'}
if len(members) != 92 or not required <= members or members & {'setflag.o', 'nanoprintf.o', 'rt_ffs_write.o'}:
    sys.exit('Unexpected runtime members; review the Release map and notices')
if not binary.stat().st_size:
    sys.exit('Empty binary')

readme = f'''AGONOIDS {v} - Copyright (C) 2026 Tobias Erichsen
GPL-3.0-or-later; no warranty.
Includes AGONVEC and statically links the modified LGPL v3 AgonDev runtime
in AGONRUNTIME-ADDON. See THIRD-PARTY-NOTICES.txt and LICENSES/.

Copy agonoids.bin to the SD card root. In MOS 3.0 or later:
  LOAD /agonoids.bin
  RUN

Matching source downloads beside this ZIP (see SOURCES.sha256):
  agonoids-{game}.tar.gz
  agonvec-{av}.tar.gz
  agonruntime-addon-{rt}.tar.gz
You may modify the runtime, relink and reverse engineer for debugging
such modifications. See RELINK.md for build and installation instructions.
'''
root = 'agonoids-doc/'
with zipfile.ZipFile(f'agonoids-{v}.zip', 'x', zipfile.ZIP_DEFLATED) as z:
    z.write(binary, 'agonoids.bin')
    z.writestr(root+'README.txt', readme)
    z.write(app/'THIRD-PARTY-NOTICES.md', root+'THIRD-PARTY-NOTICES.txt')
    z.write(app/'RELINK.md', root+'RELINK.md')
    z.write('SOURCES.sha256', root+'SOURCES.sha256')
    z.writestr(root+'runtime-members.txt', '\n'.join(sorted(members))+'\n')
    for name in ('GPL-3.0', 'LGPL-3.0', 'MIT', 'Zlib-agon-bbc-basic-adl'):
        dst = f'LICENSES/{name}.txt'
        src = app/'LICENSE' if name == 'GPL-3.0' else app/dst
        if not src.stat().st_size or src.read_bytes() != (Path('agonruntime-addon')/dst).read_bytes():
            sys.exit(f'Check license text: {name}')
        z.write(src, root+dst)
PY
sha256sum "$archive" > "$archive.sha256"
mv -- *.tar.gz "$archive.sha256" "$archive" ..
echo "Created dist/$archive, its checksum and three matching source archives."
