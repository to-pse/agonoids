#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Optional Fab Agon CLI smoke test via MOS and the emulator's serial console."""
import argparse
from pathlib import Path
import shlex
import shutil
import subprocess
import tempfile


def smoke(command, image, timed, autoexec):
    with tempfile.TemporaryDirectory(dir='build') as sd:
        shutil.copyfile(image, Path(sd)/'lab.bin')
        commands = b'LOAD /lab.bin\nRUN\n'
        if autoexec:
            (Path(sd)/'autoexec.txt').write_bytes(commands)
        with subprocess.Popen([*command,'--sdcard',str(Path(sd).resolve())],
                              stdin=subprocess.PIPE,stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT) as proc:
            try:
                if not autoexec:
                    proc.stdin.write(commands)
                    proc.stdin.flush()
                passed = started = done = False
                for line in proc.stdout:
                    text = line.decode(errors='replace').rstrip()
                    print(text,flush=True)
                    if 'FAIL' in text or 'File not found' in text:
                        raise RuntimeError(text)
                    if 'PASS hits=25058' in text:
                        passed = True
                    if 'SPACE: benchmark' in text:
                        if not passed or not timed:
                            break
                        proc.stdin.write(b' \n')
                        proc.stdin.flush()
                        started = True
                    if 'DONE. Photo' in text:
                        done = True
                        break
                if not passed or (timed and not (started and done)):
                    raise RuntimeError('missing PASS or DONE')
                proc.stdin.write(b'\x1b\n')
                proc.stdin.close()
                print(proc.stdout.read().decode(errors='replace'))
                if proc.wait():
                    raise RuntimeError('emulator exited with error')
            finally:
                if proc.poll() is None:
                    proc.terminate()


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--emu',required=True,help='agon-cli-emulator with --mos path')
    parser.add_argument('--timed',action='store_true',help='also run all 63 cells')
    parser.add_argument('--autoexec',action='store_true',help='start via autoexec.txt')
    parser.add_argument('images',nargs='+',type=Path)
    args = parser.parse_args()
    for image in args.images:
        print(image,flush=True)
        smoke(shlex.split(args.emu),image,args.timed,args.autoexec)
