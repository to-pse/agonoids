#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Function sizes and static references from AgonDev ELF, not text estimates."""
import argparse
from collections import Counter
import csv
from pathlib import Path
import re
import shlex
import subprocess

BUILD = Path('build')
LEVELS = ('Oz', 'Os', 'O2', 'O3')


def command(*args):
    return subprocess.check_output(args, text=True)


def functions(obj, writer, level):
    dis = command('ez80-none-elf-objdump','-dr', obj)
    obj.with_suffix('.dis').write_text(dis)
    sym = command('ez80-none-elf-nm','-S','--defined-only',obj)
    sizes = {name:int(size,16) for size,name in re.findall(
        r'^[0-9a-f]+ ([0-9a-f]+) T _(\w+)$',sym,re.M)}
    for name,body in re.findall(r'^[0-9a-f]+ <_(\w+)>:\n(.*?)(?=^\S|\Z)',dis,re.M|re.S):
        refs = Counter(re.findall(r'r_imm24\s+(__\w+)',body))
        writer.writerow([level,name,sizes.pop(name),sum(refs.values()),
                         ' '.join(f'{k}:{v}' for k,v in sorted(refs.items()))])
    assert not sizes, sizes


def repro(cc, tag):
    version = command(*cc, '--version')
    (BUILD/f'{tag}-version.txt').write_text(version)
    print(version.splitlines()[0])
    with open(BUILD/f'{tag}-repro.csv','w',newline='') as f:
        writer = csv.writer(f,lineterminator='\n')
        writer.writerow(['level','function','calls'])
        for level in LEVELS:
            flags = [*cc, '-'+level, '-S', 'repro.c', '-o', '-']
            asm = command(*flags)
            (BUILD/f'{tag}-{level}.s').write_text(asm)
            sections = re.split(r'^_(\w+):',asm,flags=re.M)
            assert len(sections) == 11
            for name,block in zip(sections[1::2],sections[2::2]):
                calls = re.findall(r'\bcall\s+(?:\w+,\s*)?(__\w+)',block)
                writer.writerow([level,name,' '.join(calls)])
            if tag == 'agon':
                (BUILD/f'{tag}-{level}.ll').write_text(command(*flags, '-emit-llvm'))
                with open(BUILD/f'{tag}-{level}.mir','w') as log:
                    subprocess.run([*flags, '-mllvm','-print-after=z80-prelegalizer-combiner',
                                    '-mllvm','-print-after=legalizer'],check=True,
                                   stdout=subprocess.DEVNULL,stderr=log)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--ce', help='CEdev ez80-clang command, optional')
    args = parser.parse_args()
    with open(BUILD/'codegen.csv','w',newline='') as f:
        writer = csv.writer(f,lineterminator='\n')
        writer.writerow(['level','kernel','bytes','sites','runtime_references'])
        for level in LEVELS:
            for name in (f'hit-{level}', 'hit_adl', f'probes-{level}'):
                functions(BUILD/(name+'.o'),writer,level)
    repro(['ez80-none-elf-clang'],'agon')
    if args.ce:
        repro(shlex.split(args.ce),'ce')
