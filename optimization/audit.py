#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Historical SDK name filter and A/B member comparison, not a Release audit."""
import os
from pathlib import Path
import re
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
source = root / os.environ.get('AGONDEV_SOURCE', '../agondev-license-review')
revision = '6d22823679b8d0efadc62e47b75fa669fd8ace0b'


def git(*args):
    return subprocess.check_output(['git', '-C', source, *args], text=True).strip()


def audit(maps):
    prefix = subprocess.check_output(['agondev-config', '--prefix'], text=True).strip()
    if Path(prefix).resolve().name != 'agondev-0.23' or git('rev-parse', 'v0.23') != revision:
        sys.exit('Expected AgonDev 0.23 and pinned upstream tag')
    for name in ('LICENSE', 'LICENSES/MIT.txt', 'LICENSES/LGPL-3.0.txt',
                 'LICENSES/Zlib-agon-bbc-basic-adl.txt'):
        if not (root / name).stat().st_size:
            sys.exit(f'Empty license file: {name}')
    lines = git('grep', '-ilE', 'copyright.*zilog|zilog, inc', 'v0.23', '--', 'src/lib')
    excluded = {Path(line).stem+'.o' for line in lines.splitlines()}
    excluded.update(('nanoprintf.o', 'setflag.o'))
    baseline = None
    for path in maps:
        text = path.read_text()
        members = {Path(x).name for x in re.findall(r'libagon\.a\(([^)]+)\)', text)}
        if not members or members & excluded or '/setflag.o' not in text:
            sys.exit(f'{path}: check local setflag and runtime: {sorted(members & excluded)}')
        print(f'{path}: {len(members)} runtime members, local setflag, no excluded members')
        if baseline is None:
            baseline = members
        elif members != baseline:
            sys.exit(f'Runtime differences vs first map: {sorted(members ^ baseline)}')


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit('usage: audit.py MAP [MAP ...]')
    audit(map(Path, sys.argv[1:]))
