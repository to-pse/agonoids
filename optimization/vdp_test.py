#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the linked game, VDP transport and Addon wrappers in CEmu."""
import ctypes as ct
from collections import Counter

from benchmark_csv_test import PROBE, probe_hook, watch
from cpu import ram, read, word
from game_trace import (HOOK, SYSVARS, VDP_ENTER, VDP_FENCE, VDP_LEAVE,
                        called, load_game, run_game)


def session(replies, benchmark=False, reject=False):
    # Each reply is (elapsed raw ticks, point flag). Start near 24-bit wrap
    # with a stale point reply and an unrelated flag already set.
    addr, _, cmd = load_game('adl', graphics=True)
    ram[SYSVARS:SYSVARS+3] = word(0xffffc0)
    ram[SYSVARS+4] = 0x14
    ram[addr['puts']] = 0xc9
    blocks, fences, messages, submissions = [], [], [], []
    calls = Counter()
    names = {p: k for k, p in addr.items() if k.startswith('av_vdp_') or k in (
        'mos_sysvars', 'puts', 'benchmark_frame', 'benchmark_save',
        'play_tick', 'getsysvar_time', 'vdp_getKeyCode')}

    @PROBE
    def probe(pc, sp, cycles):
        if not called(pc, sp):
            return
        name = names[pc]
        calls[name] += 1
        if name == 'puts':
            p = read(sp+3)
            messages.append(bytes(ram[p:p+64]).split(b'\0')[0])
        elif name == 'av_vdp_send' and read(sp+6) == cmd:
            submissions.append(read(sp+9))
            if reject and len(submissions) == 1:
                ram[sp+6:sp+9] = word(0)

    @HOOK
    def write(sp, cycles):
        p, n = read(sp+3), read(sp+6)
        data = bytes(ram[p:p+n])
        if data == VDP_FENCE:
            fences.append((len(blocks), ram[SYSVARS+4], calls.copy()))
            if len(fences) <= len(replies):
                dt, point = replies[len(fences)-1]
                ram[SYSVARS:SYSVARS+3] = word(read(SYSVARS)+dt)
                if point:
                    ram[SYSVARS+4] |= 4
        blocks.append(data)

    args = ['agonoids', '--no-sound']
    if benchmark:
        args += ['--benchmark=2', '--no-benchmark-csv']
    for pc in names:
        watch[pc] = 1
    probe_hook.value = ct.cast(probe, ct.c_void_p).value
    try:
        rc = run_game(addr, args, 3, write, None, 0xffffff, raw_vdp=True) & 0xffffff
    finally:
        probe_hook.value = None
        for pc in names:
            watch[pc] = 0

    assert calls['av_vdp_init'] == calls['mos_sysvars'] == 1
    assert calls['av_vdp_enter'] == calls['av_vdp_leave'] == 1
    assert calls['av_vdp_pixel'] == len(fences) == len(replies)
    assert not calls['av_vdp_request']
    assert all(flags == 0x10 for _, flags, _ in fences)
    assert blocks[0] == VDP_ENTER and blocks[-1] == VDP_LEAVE
    first, last = fences[0][0], fences[-1][0]
    uploads = blocks[5:first]
    assert len(uploads) == 328*3
    for clear, header, data in zip(uploads[::3], uploads[1::3], uploads[2::3]):
        assert clear == header[:5] + b'\x02' and header[:3] == b'\x17\0\xa0'
        assert header[5] == 0 and int.from_bytes(header[6:], 'little') == len(data)
    frames = blocks[first+1:last]
    assert list(map(len, frames)) == submissions[int(reject):]
    assert all(packet.endswith(b'\x17\0\xc3') for packet in frames)
    assert len(submissions) == (0 if len(fences) == 1 else 3)
    if benchmark:
        assert calls['play_tick'] == calls['benchmark_frame'] == (2 if len(fences) == 2 else 0)
        if frames:
            assert b'DONE' in frames[-1]
    if rc:
        assert rc == 2 and messages == [b'AGONOIDS: VDP timeout']
        assert ram[addr['transport']+7] == 2  # AV_VDP_TIMEOUT survives leave
        assert blocks[last+1:] == [VDP_LEAVE]
        for name in ('getsysvar_time', 'vdp_getKeyCode', 'play_tick', 'benchmark_frame',
                     'benchmark_save', 'av_vdp_send', 'av_vdp_init'):
            assert calls[name] == fences[-1][2][name]
    else:
        # Upload interleaves ship and flame IDs; cleanup walks the banks.
        assert not messages and Counter(blocks[last+1:-1]) == Counter(uploads[::3])
    return rc, blocks


if __name__ == '__main__':
    ok = (0, True)
    normal = session([ok, ok])
    assert normal[0] == 0 and session([(119, True), ok]) == normal
    assert session([ok, ok], benchmark=True)[0] == 0
    assert session([ok, ok], reject=True)[0] == 0
    assert session([(120, False)], benchmark=True)[0] == 2
    assert session([(120, True)])[0] == 2
    assert session([ok, (121, True)], benchmark=True)[0] == 2
    # No VBlanks, no answer: only the finite poll budget can end the wait.
    assert session([(0, False)])[0] == 2
    assert session([ok, (0, False)])[0] == 2
    print('PASS: VDP setup, packets, deadlines, stalled clock, cleanup and leave')
