#!/usr/bin/env bash
# Copyright (C) 2026 Tobias Erichsen
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")/.."
fail() { echo "release: $*" >&2; exit 1; }
for cmd in agondev-config make python3 sha256sum git; do
    command -v "$cmd" >/dev/null || fail "Missing tool: $cmd"
done
version=$(sed -nE 's/^#define AGONOIDS_VERSION "([0-9]+\.[0-9]+\.[0-9]+)"$/\1/p' include/version.h)
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || fail 'Invalid version header'
prefix=$(agondev-config --prefix)
[[ $(basename "$(realpath "$prefix")") == agondev-0.23 ]] || fail 'Expected agondev v0.23 installation'
upstream=${AGONDEV_SOURCE:-../agondev-license-review}
tag_object=6d22823679b8d0efadc62e47b75fa669fd8ace0b
revision=43b66c104c5b99a3048a4905f6dd8c8e1f8d2af3
[[ $(git -C "$upstream" rev-parse v0.23) == "$tag_object" ]] || fail 'Unexpected upstream tag'
[[ $(git -C "$upstream" rev-parse 'v0.23^{commit}') == "$revision" ]] || fail 'Unexpected runtime revision'
for f in LICENSE LICENSES/MIT.txt LICENSES/LGPL-3.0.txt LICENSES/Zlib-agon-bbc-basic-adl.txt; do
    [[ -s $f ]] || fail "Missing $f"
done
make clean
make HIT=adl
[[ -s bin/agonoids.bin && -s bin/agonoids.map ]] || fail 'Missing binary or map'
# Check the known copyright-marked sources against linked archive members.
python3 - "$upstream" <<'PY'
import pathlib, re, subprocess, sys
p = subprocess.run(['git','-C',sys.argv[1],'grep','-ilE','copyright.*zilog|zilog, inc','v0.23','--','src/lib'], capture_output=True,text=True)
if p.returncode != 0:
    sys.exit('Could not obtain known Zilog source list')
known = {pathlib.Path(x).stem+'.o' for x in p.stdout.splitlines()}
link_map = pathlib.Path('bin/agonoids.map').read_text()
linked = {pathlib.Path(x).name for x in re.findall(r'libagon\.a\(([^)]+)\)',link_map)}
if not linked: sys.exit('No runtime archive members found in map')
if known & linked: sys.exit('Known Zilog objects linked: '+', '.join(sorted(known & linked)))
if 'nanoprintf.o' in linked: sys.exit('Unexpected nanoprintf dependency; review notices')
if 'setflag.o' in linked or not re.search(r'\.text\.__setflag\s+0x\w+\s+0xc\s+obj/setflag\.o\b',link_map):
    sys.exit('Expected the local 12-byte setflag helper')
if '_hit_adl' not in link_map: sys.exit('Expected the production ADL kernel')
print(f'Checked {len(linked)} runtime members; no known Zilog objects found.')
PY
mkdir -p dist
archive="agonoids-$version.zip"
python3 - "$version" "$revision" <<'PY'
import pathlib, sys, zipfile, os, tempfile
v, rev = sys.argv[1:]
root = 'agonoids-doc/'
readme = f'''AGONOIDS {v}
Copyright (C) 2026 Tobias Erichsen
GPL-3.0-or-later; no warranty.
The local signed-comparison helper is MIT-licensed.

Copy agonoids.bin to the SD card. In MOS:
  LOAD /agonoids.bin
  RUN

Source and build instructions (release tag):
https://github.com/to-pse/agonoids/tree/v{v}

Unmodified AgonDev v0.23 runtime source and build files:
https://github.com/AgonPlatform/agondev/tree/v0.23
https://github.com/AgonPlatform/agondev/tree/{rev}

You may modify the runtime and relink the game against it.
See THIRD-PARTY-NOTICES.txt and LICENSES/.
'''
notices = f'''AGONOIDS {v} - Third-party notices

Statically linked against AgonDev v0.23 (libagon.a),
licensed under LGPL-3.0 as confirmed by its maintainer.
Runtime source and build files:
https://github.com/AgonPlatform/agondev/tree/{rev}
Derived from AgDev and CEDev:
https://github.com/pcawte/AgDev
https://github.com/CE-Programming/toolchain

Startup code (crt0.src): Paul Cawte, adapted from CE Toolchain
and init.asm by Dean Belfield (2023). The latter is under zlib terms.
https://github.com/breakintoprogram/agon-bbc-basic-adl
See LICENSES/Zlib-agon-bbc-basic-adl.txt for the original notice.

Local signed-comparison helper (src/setflag.asm):
Copyright (c) 2026 Tobias Erichsen; MIT. See LICENSES/MIT.txt.

Known Zilog copyright-marked runtime objects and nanoprintf
are not linked into this release, as checked against the linker map.
This check is not a comprehensive provenance audit.
Development tools are not distributed in this archive.

AGONOIDS source and build files:
https://github.com/to-pse/agonoids/tree/v{v}
'''
fd, tmp = tempfile.mkstemp(dir='dist'); os.close(fd)
try:
    with zipfile.ZipFile(tmp,'w',zipfile.ZIP_DEFLATED) as z:
        z.write('bin/agonoids.bin','agonoids.bin')
        z.writestr(root+'README.txt',readme)
        z.writestr(root+'THIRD-PARTY-NOTICES.txt',notices)
        for src,dst in [('LICENSE','GPL-3.0.txt'),('LICENSES/MIT.txt','MIT.txt'),('LICENSES/LGPL-3.0.txt','LGPL-3.0.txt'),('LICENSES/Zlib-agon-bbc-basic-adl.txt','Zlib-agon-bbc-basic-adl.txt')]:
            z.write(src,root+'LICENSES/'+dst)
    os.replace(tmp,f'dist/agonoids-{v}.zip')
finally:
    if os.path.exists(tmp): os.unlink(tmp)
PY
(cd dist; sha256sum "$archive" > "$archive.sha256")
echo "Created dist/$archive and dist/$archive.sha256"
echo 'Before publishing: verify source links, runtime provenance, notices and target tests.'
