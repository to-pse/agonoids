#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Verify linked AGONOIDS geometry and complete MOS streams against I13a."""
from pathlib import Path
from struct import iter_unpack, pack, pack_into, unpack_from
import sys

from audio_test import load
from benchmark_csv_test import capture, decode
from cpu import ram, read, word
from font_test import ids, screens, snapshot, SHAPES
from game_trace import HIT, HOOK, VDP_AUDIO, called, run_game

REFERENCE = Path.home() / 'agonoids-referenzen/I13a.ixWLeGQf'
GLYPHS = ids(False)


def dx(x):
    return (1 if x >= 0 else -1) * ((3*abs(x)+2)//4)


def program(data):
    """Reconstruct endpoints before rounding, including both corners of dots."""
    commands = list(iter_unpack('<BBhh', data))
    result = bytearray()
    x = prev = 0
    for i, (plot, op, u, v) in enumerate(commands):
        assert plot == 25 and op in (0, 1, 0x41, 0x61)
        x += u
        if op == 0x61:
            assert (u, v) == (2, 2)
            end = prev+1
        elif op == 0 and i+1 < len(commands) and commands[i+1][1] == 0x61:
            end = dx(x+1)-1
        else:
            end = dx(x)
        if op == 0 and i and end == prev and not v and commands[i-1][1] == 0x61:
            continue  # the tail of a large comma starts at the new pen
        result.extend(pack('<BBhh', plot, op, end-prev, v))
        prev = end
    return bytes(result)


def check_setup(normal, wide):
    assert normal[:5] == wide[:5]
    seen = set()
    for i in range(5, 425, 3):
        clear, header, data = normal[i:i+3]
        seen.add(int.from_bytes(clear[3:5], 'little'))
        assert wide[i:i+3] == [clear, header, program(data)]
    assert seen == SHAPES
    for bank in range(4):
        base = 425+bank*95
        for j in range(47):
            i = base+2*j
            header, data = normal[i:i+2]
            assert int.from_bytes(header[3:5], 'little') == 5200+47*bank+j
            expected = program(data)
            assert wide[i:i+2] == [header[:-2]+word(len(expected))[:2], expected]
        assert normal[base+94] == wide[base+94]


def text_row(out, row):
    # Each colour-prefixed field in these scenes begins and ends in a
    # visible cell. Interior spaces are represented by gaps in the MOVEs.
    if not row:
        return
    _, x, y, height = row[0]
    last = row[-1][1]
    span = last-x
    width = dx(span)+dx(4*height//6)
    if y == 8:
        left = {12: 12, 420: 475}[x]
    elif (x, y) == (450, 30):
        left = 497
    elif y == 456:
        left = 628-width
    elif y == 205 and height == 48:
        left = {244: 263, 304: 308, 364: 353}[x]
    elif height == 12 and (y == 65 or 92 <= y <= 344 and (y-92) % 28 == 0):
        left = {198: 228, 312: 314, 426: 400}[x+(span+8)//2] - width//2
    else:
        assert x == (640-span-4*height//6)//2
        left = (640-width)//2
    assert 0 <= left <= 639-width
    for pos, px, py, h in row:
        assert (py, h) == (y, height)
        pack_into('<h', out, pos+2, left+dx(px-x))


def wide_frame(data):
    """Change only the predicted X operands; preserve all other bytes."""
    out = bytearray(data)
    assert data[0] == 16 and data[-3:] == b'\x17\0\xc3'
    row = []
    pos = 1
    while pos < len(data)-3:
        if data[pos] == 18:
            text_row(out, row)
            row.clear()
            pos += 3
        elif data[pos] == 5:
            pos = data.index(4, pos+7)+1  # diagnostic bitmap line
        else:
            plot, op, x, y = unpack_from('<BBhh', data, pos)
            assert (plot, op) == (25, 4)
            if data[pos+6:pos+9] == b'\x17\0\xa0':
                key = int.from_bytes(data[pos+9:pos+11], 'little')
                if key == 5142:
                    pack_into('<h', out, pos+2, 12+dx(x-12))
                elif key in GLYPHS:
                    row.append((pos, x, y, GLYPHS[key][0]))
                else:
                    assert key in SHAPES  # unchanged world anchor
            else:
                segment = unpack_from('<BBhh', data, pos+6)
                if segment == (25, 1, 10, -10):
                    assert y == 270 and unpack_from('<BBhh', data, pos+12) == (25, 1, 10, 10)
                    pack_into('<h', out, pos+2, 320+dx(x+10-320)-8)
                    pack_into('<h', out, pos+8, 8)
                    pack_into('<h', out, pos+14, 8)
                    pos += 6
                else:
                    assert segment in ((25, 1, 1, 1), (25, 1, 2, 1))
            pos += 12
    assert pos == len(data)-3
    text_row(out, row)
    return bytes(out)


def archived(mode):
    base = REFERENCE/'checks'/('I13a-'+mode)
    data = base.with_suffix('.wire').read_bytes()
    wire = []
    pos = 0
    while pos < len(data):
        step, frame, n = (int.from_bytes(data[i:i+3], 'little') for i in range(pos, pos+9, 3))
        pos += 9
        wire.append((step, frame, data[pos:pos+n]))
        pos += n
    assert pos == len(data)
    return wire, base.with_suffix('.states').read_text(), decode(base.with_suffix('.csv').read_bytes())


def run(mode, wide):
    args = ['--benchmark=w1'] if mode != 'restart' else [
        '--benchmark=3600', '--auto=off', '--seed=123', '--auto-timing=slow',
        '--lives=1', '--start-wave=10']
    if mode != 'off':
        args.append('--sound')
    if wide:
        args.append('--aspect=16:9')
    tick = frames = 0
    states, simulation, wire = [], [], []

    def observe(a, sec, event, clocks):
        nonlocal tick, frames
        tick += event == 'step'
        frames += event == 'frame'
        sound = tuple(read(a[k], n) for k, n in (
            ('pulse_age', 3), ('pulse_phase', 3), ('shot', 1), ('extra', 1),
            ('thrust_active', 2), ('thrust_fade', 2)))
        states.append(f'{event} {clocks} {snapshot(a, sec).hex()} {sound}\n')
        simulation.append((event, clocks, snapshot(a, sec, simulation=True), sound))

    kw = {'delays': (2,)} if mode == 'restart' else {}
    _, row, output, csv, depth, end = capture(
        args, loader=lambda _: load(Path('..')), observe=observe,
        wire=lambda d: wire.append((tick, frames, d)), **kw)
    assert output == 'Benchmark OK\nCSV OK /agonoids-bench-v2-000001.csv\n'
    assert tick == 3600 and end == ('EE70E643' if mode == 'restart' else '10A1CA66')
    assert int(row['end_hash']) == int(end, 16)
    assert row['ao_game_overs'] == ('1' if mode == 'restart' else '0')
    assert row['reference'] == ('REFERENCE' if mode == 'off' and not wide else 'MODIFIED')
    assert row['aspect_req'] == ('16:9' if wide else '')
    assert row['aspect_origin'] == ('CLI:SKIPPED' if wide else 'DEFAULT:SKIPPED')
    assert row['aspect_config'] == row['aspect_render'] == ('16:9' if wide else '4:3')
    print(mode, row['aspect_render'], end, frames-1, 'frames, stack', depth,
          'MOS', len(wire), sum(len(d) for _, _, d in wire), flush=True)
    return wire, ''.join(states), row, simulation, csv


def compare(mode):
    old, states, row = archived(mode)
    normal, actual, narrow, sim, _ = run(mode, False)
    assert normal == old and actual == states
    assert list(row) == list(narrow)
    assert {k for k in row if row[k] != narrow[k]} <= {'game_commit', 'game_dirty', 'build_flags', 'build_id'}
    wide, _, report, other, _ = run(mode, True)
    assert sim == other and len(normal) == len(wide)
    assert {k for k in report if report[k] != narrow[k]} <= {
        'reference', 'aspect_req', 'aspect_config', 'aspect_render', 'aspect_origin'}
    check_setup([d for _, _, d in normal], [d for _, _, d in wide])
    for i, ((t, f, a), (u, g, b)) in enumerate(zip(normal, wide)):
        assert (t, f) == (u, g)
        if i < 805:
            continue
        if a[0] == 16:
            assert b == wide_frame(a), (mode, t)
        elif a.startswith(b'\4\x0c'):
            assert b == a.replace(b' REFERENCE', b' MODIFIED').replace(b'ASPECT 4:3', b'ASPECT 16:9')
        else:
            assert a == b
    assert sum(d.startswith(VDP_AUDIO) for _, _, d in wide) == {'off': 0, 'on': 1871, 'restart': 200}[mode]


def menus():
    old = screens(lambda _: load(REFERENCE))
    assert screens(lambda _: load(Path('..'))) == old
    wide = screens(lambda _: load(Path('..')), ['--aspect=16:9'])
    assert [wide_frame(d) for d in old] == wide


def seams(root, aspect):
    """Supply bodies before the real simulation step, never edit its output."""
    a, _, _ = load(root)
    frames, events = [], []

    def body(name, i, x, y, vx=0, vy=0, kind=0):
        p = a[name]+15*i
        ram[p:p+15] = pack('<iihhBBB', x*256, y*256, vx, vy, 10, kind, 0)

    @HIT
    def before(sp):
        if not called(a['play_tick'], sp):
            return
        k = len(frames)
        ram[a['rocks']:a['rocks']+28*15] = bytes(28*15)
        body('rocks', 0, 0, 0, -256, -256)
        body('rocks', 1, 639, 479, 256, 256, 1)
        body('rocks', 2, 639, 200, kind=2)
        body('shots', 0, 1, 200)  # across the X seam from the small rock
        body('shots', 1, 639, 80, 256)
        body('parts', 0, 0, 300, -256)
        body('enemy', 0, 400, 0, 0, -256)
        body('ships', 0, 320, 240)
        ram[a['ships']+15:a['ships']+19] = bytes([k, 0, 0, 0])  # no shield blink
        ram[sp+3:sp+6] = word(1)  # thrust

    @HOOK
    def frame(sp, cycles):
        p, n = read(sp+3), read(sp+6)
        packet = bytes(ram[p:p+n])
        if packet[0] == 16:
            frames.append(packet)
            events.append((read(a['score'], 4), ram[a['rocks']+42], ram[a['shots']+12]))

    args = ['agonoids', '--benchmark=64', '--auto=off', '--no-benchmark-csv', '--aspect='+aspect]
    rc = run_game(a, args, 65, frame, before, a['play_tick'])
    assert rc & 0xffffff == 0 and len(frames) == 64
    for k, data in enumerate(frames):
        assert events[k] == (100*(k+1), 0, 0)
        for key in (5010+k, 5074+k):
            assert b'\x17\0\xa0'+word(key)[:2]+b'\1' in data
        for x, y in ((639, 479), (0, 0), (0, 80), (639, 300), (400, 479)):
            assert pack('<BBhh', 25, 4, x, y) in data
    return frames


def boundaries():
    original = seams(REFERENCE, '4:3')
    assert original == seams(Path('..'), '4:3')
    assert [wide_frame(d) for d in original] == seams(Path('..'), '16:9')


if __name__ == '__main__':
    if len(sys.argv) > 1:
        REFERENCE = Path(sys.argv[1])
    menus()
    boundaries()
    for mode in ('off', 'on', 'restart'):
        compare(mode)
    print('PASS: aspect geometry, glyphs, screens, simulation, packets and CSV')
