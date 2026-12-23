#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the linked game and writer. Only external I/O is simulated in RAM."""
import csv
import ctypes as ct
from itertools import cycle
import re

from benchmark_test import (CLOCK, HASH_KIND, ONE_STEP_HASH, REFERENCE_HASH,
                            RESTART_HASH, called, state_hash)
from cpu import cpu, ram, read, word
from game_trace import HIT, HOOK, KEYMAP, load_game, run_game

PROBE = ct.CFUNCTYPE(None, ct.c_uint32, ct.c_uint32, ct.c_uint32)
watch = (ct.c_ubyte * len(ram)).in_dll(cpu, 'watch')
probe_hook = ct.c_void_p.in_dll(cpu, 'game_probe')
minimum = ct.c_uint32.in_dll(cpu, 'probe_min_sp')
DELAY = (2, 4, 8, 2, 18, 6)


def decode(data):
    assert data.endswith(b'\n') and data.count(b'\n') == 2 and b'\r' not in data
    header, row = csv.reader(data.decode('ascii').splitlines())
    assert len(header) == len(set(header)) == len(row) == 126
    assert len(','.join(header)) == 1406 and header[88] == 'end_hash'
    assert row[:4] == ['2', '1', '1', 'AGONOIDS']
    return dict(zip(header, row))


def capture(args, delays=DELAY, fault=None, abort=None, variant='adl', samples=None,
            loader=load_game, observe=None, wire=None):
    addr, sections, cmd = loader(variant)
    # All keys and both active-low joysticks pressed. Only the separate
    # Esc poll may affect a benchmark, even in a manual-control profile.
    ram[KEYMAP:KEYMAP+16] = b'\xff'*16
    joy = addr['getJoystickButtons']
    ram[joy+1:joy+3] = b'\0\0'
    controls = ('mos_getkbmap', 'av_input_read', 'getJoystickButtons', 'vdp_getKeyMap')
    calls, packets, writes, console, steps = [], [], [], [], []
    buffers = []
    source = cycle(delays)
    now = 0xffffffc0
    clocks = 0
    # Simulate one unused name and an initially empty medium. Return FRESULT
    # in A and write the actual transfer length via the fourth argument.
    fs = ('ffs_stat', 'ffs_fopen', 'rt_ffs_write', 'ffs_fclose')
    for name in fs:
        if name in addr:
            pc = addr[name]
            ram[pc:pc+3] = bytes([0x3e, 0, 0xc9])
    for name in ('puts', 'fputs'):
        ram[addr[name]] = 0xc9
    if fault in ('PACKET', 'OVERSIZE', 'RESULT_TEXT'):
        pc = addr['benchmark_report' if fault == 'RESULT_TEXT' else 'render']
        ram[pc:pc+5] = b'\x21' + word(4097 if fault == 'OVERSIZE' else 0) + b'\xc9'
    entries = {pc: name for name, pc in addr.items() if
               name in controls or name.startswith(('ffs_', 'mos_f', 'rt_ffs_', 'av_csv_', 'av_report_', 'av_score')) or
               name in ('hs_load', 'hs_insert', 'av_mos_lookup_readvar', 'benchmark_save',
                        'av_benchmark_csv_save', 'puts', 'fputs')}

    submissions = []
    if 'av_vdp_send' in addr:
        entries[addr['av_vdp_send']] = 'av_vdp_send'

    @PROBE
    def probe(pc, sp, cycles):
        if not called(pc, sp):
            return
        name = entries[pc]
        if name == 'av_vdp_send':
            if read(sp+6) != cmd:  # av_vdp_enter sends its own mode block
                return
            submissions.append((read(sp+6), read(sp+9)))
            if (fault == 'REJECT_FRAME' and not packets) or (fault == 'REJECT_DONE' and packets):
                # Exercise the actual local rejection, before mos_puts.
                ram[sp+6:sp+9] = word(0)
            return
        calls.append((name, clocks, len(packets)))
        if name == 'ffs_stat':
            info = read(sp+3)
            ram[pc+1] = 0 if writes else 4  # FR_NO_FILE
            ram[info:info+9] = sum(map(len, writes)).to_bytes(4, 'little') + bytes(5)
        elif name == 'rt_ffs_write':
            p, n, actual = read(sp+6), read(sp+9), read(sp+12)
            buffers.append(p)
            if fault == 'SHORT_WRITE' and writes:
                n -= 1
            ram[actual:actual+3] = word(n)
            writes.append(bytes(ram[p:p+n]))
        elif name in ('puts', 'fputs'):
            p = read(sp+3)
            console.append(bytes(ram[p:p+256]).split(b'\0')[0] + (b'\n' if name == 'puts' else b''))

    @CLOCK
    def clock():
        nonlocal clocks, now
        if samples is not None:
            # Explicit start, polls and submissions, including polls with no frame.
            now = samples[min(clocks, len(samples)-1)]
        elif clocks % 2:
            now += next(source)
        clocks += 1
        return now & 0xffffffff

    @HIT
    def tick(sp):
        if called(addr['play_tick'], sp):
            if observe:
                observe(addr, sections, 'step', clocks)
            steps.append(sp)

    @HOOK
    def frame(sp, cycles):
        p, n = read(sp+3), read(sp+6)
        if observe:
            observe(addr, sections, 'frame', clocks)
        packets.append((len(steps), p, bytes(ram[p:p+n])))

    for pc in entries:
        watch[pc] = 1
    minimum.value = 0xaff00
    probe_hook.value = ct.cast(probe, ct.c_void_p).value
    try:
        rc = run_game(addr, ['agonoids', *args], abort if abort is not None else 4000,
                      frame, tick, addr['play_tick'], clock, wire=wire) & 0xffffff
    finally:
        probe_hook.value = None
        for pc in entries:
            watch[pc] = 0
    output = b''.join(console).decode('ascii')
    if samples is not None:
        assert clocks == len(samples), (clocks, samples)
    assert all(p == cmd and packet.endswith(b'\x17\0\xc3') for _, p, packet in packets)
    if 'av_vdp_send' in addr:
        rejected = fault in ('REJECT_FRAME', 'REJECT_DONE')
        assert len(submissions) == len(packets) + rejected
        assert all(p == cmd and 0 < n <= 4096 for p, n in submissions)
        assert submissions[:len(packets)] == [(p, len(data)) for _, p, data in packets]
    assert not any(name in ('hs_load', 'hs_insert') or name.startswith('av_score') for name, _, _ in calls)
    assert not any(name in controls for name, _, _ in calls)
    # Environment validation can use the token writer before the first tick.
    # All other CSV and SD work must follow the final tick and pending page.
    for name, at, count in calls:
        if name.startswith(('av_mos_', 'av_report_env')):
            assert at == 0
        elif at == 0 and name in ('av_csv_begin', 'av_csv_token'):
            continue
        else:
            assert (at, count) == (clocks, len(packets)), (name, at, count)
    ops = [n for n, _, _ in calls if n.startswith(('ffs_', 'mos_f', 'rt_ffs_'))]
    enabled = 'benchmark_save' in addr and '--no-benchmark-csv' not in args
    if enabled:
        assert ops == [*fs[:3], *fs[2:]] + ([] if fault == 'SHORT_WRITE' else ['ffs_stat']), ops
        assert len(writes) == 2 and len(writes[0]) == 1407
        assert buffers[1] == cmd and buffers[0] != cmd
        assert sum(n == 'av_report_env_read' for n, _, _ in calls) == 1
    else:
        assert not ops and not writes and not any('csv' in n or 'report_env' in n for n, _, _ in calls)
    assert rc == int(bool(fault)), (rc, output)
    data = b''.join(writes)
    row = decode(data) if data and fault != 'SHORT_WRITE' else {}
    if row:
        assert int(row['steps']) == len(steps)
        assert int(row['frames']) == sum(packet[0] == 16 for _, _, packet in packets)
        assert sum(int(row[k]) for k in row if k.startswith('ao_dt')) == int(row['frames'])
    ends = int(row.get('ao_game_overs', 0))
    return packets, row, output, data, 0xaff00 - minimum.value, state_hash(addr, len(steps), ends)


def references():
    for wave, seed in [(1, 123), (10, 4242)]:
        digest = REFERENCE_HASH[wave]
        args = [f'--benchmark=w{wave}']
        packets, row, output, _, depth, end = capture(args)
        off = capture([*args, '--no-benchmark-csv'])
        assert packets == off[0] and end == off[-1] == digest
        assert output == 'Benchmark OK\nCSV OK /agonoids-bench-v2-000001.csv\n'
        assert row['end_hash_kind'] == HASH_KIND
        assert row['end_hash'] == str(int(digest, 16)) and row['ao_game_overs'] == '0'
        assert row['seed'] == str(seed) and row['reference'] == 'REFERENCE'
        assert row['ao_selection'] == 'named' and row['ao_controller'] == 'COMPLETE'
        assert not any(v for k, v in row.items() if k.endswith('_req'))
        assert not any(list(row.values())[73:87])
        text = packets[-1][2][4:-3].decode('ascii')
        for key, label in [('fps', 'AVG'), ('fps_min', 'MIN'), ('fps_max', 'MAX'),
                           ('frames', 'FRAMES'), ('ticks', 'MOS TICKS'), ('steps', 'SIM TICKS')]:
            assert re.search(label + r' ([0-9.]+)', text)[1] == row[key]
        assert re.findall(r': +(\d+)', text) == list(row.values())[-17:]
        assert row['window_count'] == re.search(r'TICKS\) (\d+)', text)[1]
        legacy = ['--benchmark=3600'] + (['--seed=4242', '--start-wave=10'] if wave == 10 else [])
        other = capture(legacy)
        assert other[0][:-1] == packets[:-1] and other[-1] == digest
        assert other[1]['ao_selection'] == 'legacy' and other[1]['profile'] == 'w1'
        assert other[1]['reference'] == ('REFERENCE' if wave == 1 else 'MODIFIED')
        assert other[1]['steps_req'] == '3600'
        print(wave, digest, len(packets)-1, 'frames, stack on/off', depth, off[4], flush=True)


def clock_cases():
    # Polls at 0,1,1 must not simulate (even when RET prefetches play_tick).
    # Submit at 3 after polling at 2; that timestamp is not a scheduler poll.
    # At 41 drop one whole step, keep the odd tick, and owe nothing at 41.
    offsets = [0, 0, 1, 1, 2, 3, 5, 5, 6, 6, 22, 22, 41, 41, 41, 42, 43]
    for start in (0xfffffe, 0xfffffffe):
        samples = [start + dt for dt in offsets]
        packets, row, *_ = capture(['--benchmark=20'], samples=samples)
        assert [n for n, _, _ in packets[:-1]] == [1, 2, 3, 11, 19, 20]
        assert row['ticks'] == '43' and row['frames'] == '6'
        assert row['ao_dt2'] == row['ao_dt16plus'] == '2'

    # Maximum valid gap plus pending phase. Elapsed time exceeds 24 bits.
    wrap = 1 << 24
    packets, row, *_ = capture(['--benchmark=9'], samples=[0, 1, wrap, wrap, wrap+2, wrap+3])
    assert [n for n, _, _ in packets[:-1]] == [8, 9]
    assert int(row['ticks']) == wrap+3 and row['window_count'] == '1'

    # Discard both debt and phase on a long gap, but keep the measurement.
    for gap in (wrap, wrap+19, 2*wrap+2):
        base = 1 + gap
        samples = [0, 1, base, base+1, base+2, base+3]
        packets, row, *_ = capture(['--benchmark=1'], samples=samples)
        assert len(packets) == 2 and row['end_hash'] == str(int(ONE_STEP_HASH, 16))
        assert int(row['ticks']) == base+3 and row['ao_dt16plus'] == '1'


def edge_cases():
    one = capture(['--benchmark=1'])
    r = one[1]
    assert r['fps'] == r['fps_min'] == r['fps_max'] == '60.0' and r['ao_short_run'] == '1'
    for variant in ('ref', 'combo'):
        assert capture(['--benchmark=1'], variant=variant)[1]['ao_kernel'] == variant.upper()
    same = capture(['--benchmark=w10', '--benchmark-steps=3600', '--seed=4242',
                    '--start-wave=10', '--lives=3', '--aspect=4:3', '--auto=full',
                    '--auto-timing=fast', '--no-sound', '--ufo', '--damping',
                    '--hyperspace', '--diag', '--highscore'], abort=3)[1]
    assert same['reference'] == 'REFERENCE'
    assert all(v for k, v in same.items() if k.endswith('_req'))
    assert capture(['--benchmark', '--aspect=16:9'], abort=3)[1]['reference'] == 'MODIFIED'
    r = capture(['--benchmark', '--benchmark-steps=9', '--aspect=16:9', '--sound',
                 '--auto=fire', '--auto-timing=slow', '--lives=1', '--start-wave=10',
                 '--no-ufo', '--no-damping', '--no-hyperspace', '--diag', '--highscore',
                 '--seed=99'], (18,))[1]
    assert r['ao_selection'] == 'default' and r['frames'] == r['ao_dt16plus'] == '2'
    assert r['aspect_config'] == r['aspect_req'] == r['aspect_render'] == '16:9'
    assert r['diag_req'] == r['highscore_req'] == 'ON' and r['diag'] == r['highscore'] == 'OFF'
    for key, v in dict(auto='FIRE', sound='ON', ao_ufo='OFF', ao_damping='OFF', seed='99',
                       ao_hyperspace='OFF', ao_lives='1', ao_start_wave='10', ao_auto_timing='SLOW').items():
        assert r[key+'_req'] == r[key] == v
    for frames in (0, 3):
        packets, r, *_ = capture(['--benchmark'], abort=frames)
        assert len(packets) == frames and r['status'] == r['run_status'] == r['ao_controller'] == 'ABORTED'
        assert r['reason'] == r['run_reason'] == 'USER' and not r['end_hash']
        if not frames:
            assert not r['fps'] and not r['fps_min'] and not r['fps_max']
    for budget, controller in [(1, 'COMPLETE'), (2, 'FAILED')]:
        for fault in ('PACKET', 'OVERSIZE', 'REJECT_FRAME'):
            packets, r, *_ = capture([f'--benchmark={budget}'], fault=fault, samples=[0, 2])
            assert not packets and r['ao_controller'] == controller and r['steps'] == '1'
            assert r['status'] == r['run_status'] == 'ERR' and r['reason'] == r['run_reason'] == 'PACKET'
            assert not r['end_hash_kind'] and not r['end_hash']
    for fault in ('RESULT_TEXT', 'REJECT_DONE'):
        packets, r, *_ = capture(['--benchmark=1'], fault=fault, samples=[0, 2, 2])
        assert len(packets) == 1 and r['status'] == 'OK' and r['end_hash'] == one[1]['end_hash']
        assert r['run_status'] == 'ERR' and r['run_reason'] == 'RESULT_TEXT'
    bad = capture(['--benchmark=1'], fault='SHORT_WRITE')
    assert bad[0] == one[0] and bad[3] == one[3][:-1]
    assert bad[2].startswith('Benchmark OK\nCSV ERR SHORT_WRITE ')
    restart = capture(['--benchmark=3600', '--auto=off', '--sound', '--seed=123',
                       '--auto-timing=slow', '--lives=1', '--start-wave=10'], (2,))
    assert restart[1]['ao_game_overs'] == '10' and restart[-1] == RESTART_HASH
    assert int(restart[1]['end_hash']) == int(restart[-1], 16)


if __name__ == '__main__':
    clock_cases()
    edge_cases()
    references()
    print('PASS: benchmark CSV, request snapshot, SD boundaries, errors and identical submissions')
