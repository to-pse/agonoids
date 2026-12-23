#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare the linked game's MOS stream and simulation against I12b."""
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import re
import subprocess
import sys

from benchmark_csv_test import capture, DELAY
from benchmark_test import CLOCK
from cpu import ram, read, word
from font_test import snapshot
from game_trace import (HOOK, SYSVARS, VDP_AUDIO, VDP_FENCE, VDP_GP, VDP_LEAVE,
                        load_image, run_game)
from vdp_test import clear, font_cleanup

REFERENCE = Path.home() / 'agonoids-referenzen/I12b.yuOjRa1J'
WAVES = [0, 5, 4, 1, 1, 0, 1, 5, 5, 1]


def command(channel, op, *args):
    return VDP_AUDIO + bytes([channel, op, *args])


def setup():
    packets = [VDP_GP+b'\5']
    for c, wave in enumerate(WAVES):
        packets.extend([command(c, 8), command(c, 9), command(c, 6, 0),
                        command(c, 7, 0), command(c, 4, wave)])
    return packets + [command(1, 6, 1, 0, 0, 70, 0, 25, 40, 0),
                      command(2, 6, 1, 0, 0, 180, 0, 20, 80, 0)]


def release(count):
    return [command(c, 9)+command(c, 6, 0)+command(c, 7, 0)+command(c, 4, 0)
            for c in reversed(range(count))] + [VDP_GP+b'\6']


def load(root, development=True):
    suffix = '-development' if development else ''
    base = root/('bin'+suffix)
    if root == REFERENCE and development:
        assert sha256((base/'agonoids.bin').read_bytes()).hexdigest() == (
            '009dc407fada6005bb26c742ee4e2e748d53d10efd0792aefdef9c7922d2c86c')
    objects = root/('obj'+suffix)

    def symbols(name):
        return subprocess.check_output(['ez80-none-elf-nm', objects/name], text=True)

    a, sec, cmd = load_image(base, symbols('main.o'))
    sound = int(re.search(r'^ \.bss\s+(0x\w+)\s+\S+ \S+/sound\.o$',
                          (base/'agonoids.map').read_text(), re.M)[1], 16)
    for offset, name in re.findall(r'^(\w+) b _(\w+)$', symbols('sound.o'), re.M):
        a[name] = sound+int(offset, 16)
    return a, sec, cmd


def benchmark(root, args, delays):
    states, wire = [], []
    tick = frames = 0

    def observe(a, sec, event, clocks):
        nonlocal tick, frames
        tick += event == 'step'
        frames += event == 'frame'
        # The old shutdown also reset private counters before the DONE page.
        sound = tuple(read(a[k], n) for k, n in (
            ('pulse_age', 3), ('pulse_phase', 3), ('shot', 1), ('extra', 1),
            ('thrust_active', 2), ('thrust_fade', 2)))
        states.append((event, clocks, snapshot(a, sec), sound))

    packets, row, output, data, depth, end = capture(
        args, delays, loader=lambda _: load(root), observe=observe,
        wire=lambda d: wire.append((tick, frames, d)))
    assert len(states) == 3600+len(packets) and row['steps'] == '3600'
    assert output == 'Benchmark OK\nCSV OK /agonoids-bench-v2-000001.csv\n'
    assert packets[-1][2].startswith(b'\4\x0c') and int(row['end_hash']) == int(end, 16)
    return states, wire, row, end, depth, data


def live_reference(events):
    """Translate only the reviewed changes, retaining step and frame boundaries."""
    levels, waves, freq = [0]*10, WAVES.copy(), [None]*10
    expected, counts = [], Counter()
    for tick, frame, d in events:
        assert d.startswith(VDP_AUDIO)
        c, op = d[3:5]
        assert len(d) == {0: 10, 2: 6, 3: 7, 4: 6, 10: 5}[op]
        if op == 0:
            if levels[c]:
                counts['retrigger'] += 1
                counts[f'retrigger {c}'] += 1
                d = command(c, 9)+d
            levels[c] = d[-5]
            freq[c] = d[-4:-2]
        elif op == 2:
            if not levels[c] or levels[c] == d[5]:
                counts['redundant volume'] += 1
                continue
            levels[c] = d[5]
            if not levels[c]:
                counts['stop'] += 1
                d = command(c, 9)
        elif op == 3:
            assert levels[c]
            if freq[c] == d[5:]:
                counts['redundant pitch'] += 1
                continue
            freq[c] = d[5:]
        elif op == 4:
            assert not levels[c]
            if waves[c] == d[5]:
                counts['redundant wave'] += 1
                continue
            waves[c] = d[5]
        else:
            assert c in (4, 9) and not levels[c]
            counts['reset'] += 1
            continue
        # Never split an IDLE/PLAY pair or merge two simulation steps.
        if expected and expected[-1][:2] == (tick, frame) and len(expected[-1][2])+len(d) <= 64:
            d = expected.pop()[2]+d
        expected.append((tick, frame, d))
    return expected, counts


def split(wire, new):
    first, last = [i for i, (_, _, d) in enumerate(wire) if d == VDP_FENCE]
    assert first == 805+(53 if new else 32)
    start = [d for _, _, d in wire[805:first]]
    if new:
        assert start == setup()
    else:
        assert len(start) == 32 and sum(map(len, start[:29])) == 171
        assert [d for d in start[:29] if d[4] == 6] == setup()[-2:]
        assert sorted(d for d in start[:29] if d[4] == 4) == [
            command(i, 4, wave) for i, wave in enumerate(WAVES)]
        assert start[-3:] == [command(9, 2, 0), command(9, 10), command(9, 4, 1)]
    # Release follows the last game frame and precedes DONE.
    stop = max(i for i, (_, _, d) in enumerate(wire) if d[0] == 16 and d.endswith(b'\x17\0\xc3'))+1
    shutdown = [d for _, _, d in wire[stop:last-1]]
    assert wire[last-1][2].startswith(b'\4\x0c')
    if new:
        assert shutdown == release(10)
    else:
        assert all(d.startswith(VDP_AUDIO) for d in shutdown)
    live = [e for e in wire[first:stop] if e[2].startswith(VDP_AUDIO)]
    graphics = wire[:805]+[e for e in wire[first:stop] if not e[2].startswith(VDP_AUDIO)]
    # The two audio GPs advance the sequence for the four font release GPs.
    gp = 4
    for t, f, d in wire[last-1:]:
        if d.startswith(VDP_GP):
            gp += 1
            assert d == VDP_GP+bytes([gp+2*new])
            d = VDP_GP+bytes([gp])
        graphics.append((t, f, d))
    assert gp == 8
    return graphics, live, shutdown


def compare(args, expected_hash, delays=DELAY):
    old = benchmark(REFERENCE, args, delays)
    new = benchmark(Path('..'), args, delays)
    assert old[3] == new[3] == expected_hash
    assert old[0][:-1] == new[0][:-1] and old[0][-1][:3] == new[0][-1][:3]
    assert list(old[2]) == list(new[2])
    changes = {k for k in old[2] if old[2][k] != new[2][k]}
    assert {'build_flags', 'build_id'} <= changes <= {'game_commit', 'game_dirty', 'build_flags', 'build_id'}
    if '--sound' not in args:
        assert old[1] == new[1] and not any(d.startswith(VDP_AUDIO) for _, _, d in new[1])
        checks = REFERENCE/'checks'
        assert old[5] == (checks/'I12b-W1.csv').read_bytes()
        assert [[e, t, s.hex()] for e, t, s, _ in old[0]] == json.loads((checks/'W1-states.json').read_text())
        assert b''.join(word(len(d))+d for _, _, d in old[1]) == (checks/'W1-mos.bin').read_bytes()
    else:
        graphics, events, stop = split(old[1], False)
        actual, live, _ = split(new[1], True)
        assert graphics == actual
        expected, counts = live_reference(events)
        assert expected == live
        if expected_hash == '10A1CA66':
            audio = [d for _, _, d in old[1] if d.startswith(VDP_AUDIO)]
            assert (len(audio), sum(map(len, audio))) == (2370, 17919)
            assert [t for t, _, d in events if d.startswith(command(3, 0))] == [3068, 3074, 3080]
            assert not any(3068 <= t <= 3085 and d.startswith(command(9, 0)) for t, _, d in events)
            assert counts['retrigger 7'] == 34 and counts['retrigger 1'] == 152
            hits = Counter(t for t, _, d in events if d.startswith(command(1, 0)))
            assert [t for t in hits if hits[t] == 2] == [903, 2062, 2565, 3133]
            assert {d[3] for t, _, d in events if t == 3211} == {0, 1, 4, 7}
            assert {d[3] for _, _, d in events if not d[4]} == {0, 1, 3, 4, 5, 6, 7, 9}
            assert (len(live), sum(len(d) for _, _, d in live)) == (1809, 19736)
        else:
            assert new[2]['ao_game_overs'] == '1'
            assert any(d.startswith(command(2, 0)) for _, _, d in events)
        print('Live writes/bytes:', len(events), sum(len(d) for _, _, d in events),
              '->', len(live), sum(len(d) for _, _, d in live), 'max', max(len(d) for _, _, d in live),
              'old shutdown', len(stop), sum(map(len, stop)), dict(counts))
    print(expected_hash, new[2]['sound'], new[2]['frames'], 'stack', old[4], new[4], flush=True)
    return old, new


def lifecycle(fault=None, development=True):
    """Reply only to setup, GP and Point. Escape after three frames."""
    addr, _, _ = load(Path('..'), development)
    ram[addr['puts']] = 0xc9
    ram[SYSVARS+4] = 0x18  # stale audio and an unrelated flag
    blocks, flags = [], []
    requests = setup()
    owned = {'enable': 3, 'channel': 3, 'timeout': 4}.get(fault, 10)
    size = {'enable': 17, 'channel': 17, 'timeout': 18}.get(fault, len(requests))

    @HOOK
    def write(sp, cycles):
        p, n = read(sp+3), read(sp+6)
        d = bytes(ram[p:p+n])
        blocks.append(d)
        if d.startswith(VDP_GP):
            if fault == 'release' and d[3] == 6:
                ram[SYSVARS+0x37] = 7
            else:
                ram[SYSVARS+0x37] = d[3]
        elif d == VDP_FENCE:
            if fault == 'point':
                ram[SYSVARS:SYSVARS+3] = word(120)
            else:
                ram[SYSVARS+4] |= 4
        elif d.startswith(VDP_AUDIO) and len(blocks) <= 805+size:
            flags.append(ram[SYSVARS+4])
            if fault == 'timeout' and d == command(3, 9):
                ram[SYSVARS:SYSVARS+3] = word(120)
                return
            bad = fault == 'channel' and d == command(3, 8)
            reject = ((fault == 'enable' and d == command(3, 8)) or
                      (fault == 'adsr' and d == requests[-1]))
            ram[SYSVARS+13:SYSVARS+15] = bytes([d[3]+bad, int(not reject)])
            ram[SYSVARS+4] |= 8

    @CLOCK
    def fail_live():
        # Inject a sticky mismatch just before the first live submission.
        now = 2 if ram[addr['transport']+7] else 0
        ram[addr['transport']+7] = 3
        return now

    if development:
        # Fail the release GP on a completed run: even the prepared DONE
        # page must not be sent. Otherwise cancel the longer run with Esc.
        budget = 3 if fault == 'release' else 20
        args = ['agonoids', f'--benchmark={budget}', '--sound', '--no-benchmark-csv']
    else:
        args = ['agonoids', '--auto=full', '--seed=123']
    rc = run_game(addr, args, 3, write, None, 0xffffff,
                  fail_live if fault == 'live' else None, raw_vdp=True) & 0xffffff
    assert rc == (2 if fault else 0) and blocks[-1] == VDP_LEAVE
    assert ram[addr['transport']+7] == {
        'timeout': 2, 'point': 2, 'channel': 3, 'release': 3, 'live': 3}.get(fault, 0)
    assert flags == [0x10]*(size-1)
    assert blocks[805:805+size] == requests[:size]
    tail = blocks[805+size:-1]
    if fault in ('timeout', 'channel', 'point', 'live'):
        expected = [VDP_FENCE] if fault in ('point', 'live') else []
        assert tail == expected+[command(i, 9) for i in reversed(range(owned))]
        return
    if fault not in ('enable', 'adsr'):
        assert tail.pop(0) == VDP_FENCE
        last = [i for i, d in enumerate(tail) if d.endswith(b'\x17\0\xc3')]
        assert len(last) == 3 and all(tail[i][0] == 16 for i in last)
        assert any(d.startswith(command(7, 0)) for d in tail[:last[-1]])
        tail = tail[last[-1]+1:]
    expected = release(owned)
    if fault != 'release':
        expected += [VDP_FENCE]+font_cleanup(188, initial_gp=2)
        expected += [clear(i) for i in (*range(5000, 5009), *range(5010, 5138), 5140, 5141, 5142)]
    assert tail == expected


if __name__ == '__main__':
    if len(sys.argv) > 1:
        REFERENCE = Path(sys.argv[1])
    lifecycle(development=False)
    for fault in (None, 'enable', 'adsr', 'timeout', 'channel', 'point', 'live', 'release'):
        lifecycle(fault)
    print('PASS: Esc, partial ownership, rejection, timeout, mismatch and emergency stop')
    compare(['--benchmark=w1'], '10A1CA66')
    compare(['--benchmark=w1', '--sound'], '10A1CA66')
    compare(['--benchmark=3600', '--auto=off', '--sound', '--seed=123',
             '--auto-timing=slow', '--lives=1', '--start-wave=10'], 'EE70E643', (2,))
