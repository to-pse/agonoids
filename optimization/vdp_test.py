#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the linked game, VDP transport and Addon wrappers in CEmu."""
import ctypes as ct
from collections import Counter

from benchmark_csv_test import PROBE, probe_hook, watch
from cpu import ram, read, word
from game_trace import (HOOK, SYSVARS, VDP_ENTER, VDP_FENCE, VDP_GP, VDP_LEAVE,
                        called, load_game, run_game)


def clear(i):
    return b'\x17\0\xa0' + word(i)[:2] + b'\x02'


def font_uploads(blocks, count, initial_gp=0):
    pos = 0
    for i in range(count):
        header, data = blocks[pos:pos+2]
        prefix = clear(5200+i)
        assert header == prefix + prefix[:5] + b'\0' + word(len(data))[:2]
        assert 0 < len(data) <= 102 and len(data) % 6 == 0
        pos += 2
        if i % 47 == 46:
            assert blocks[pos] == VDP_GP + bytes([(initial_gp + i//47 + 1) & 255])
            pos += 1
    assert pos == len(blocks)
    if count == 188:
        assert pos == 380 and sum(map(len, blocks)) == 9656


def font_cleanup(count, stop=0, initial_gp=0):
    packets = []
    gp = count//47
    while count:
        first = (count-1)//47*47
        packets.extend(clear(5200+i) for i in reversed(range(first, count)))
        gp += 1
        packets.append(VDP_GP + bytes([(initial_gp + gp) & 255]))
        if gp == stop:
            break
        count = first
    return packets


def session(replies, benchmark=False, reject=False, local=False, fail_gp=0, mismatch=False,
            initial_gp=0):
    # Each reply is (elapsed raw ticks, point flag). Start near 24-bit wrap
    # with a stale point reply and an unrelated flag already set.
    addr, _, cmd = load_game('adl', graphics=True)
    ram[SYSVARS:SYSVARS+3] = word(0xffffc0)
    ram[SYSVARS+4] = 0x14
    ram[SYSVARS+0x37] = initial_gp
    ram[addr['puts']] = 0xc9
    blocks, fences, messages, submissions = [], [], [], []
    calls = Counter()
    banks, errors = [], []
    names = {p: k for k, p in addr.items() if k.startswith('av_vdp_') or k in (
        'mos_sysvars', 'puts', 'benchmark_frame', 'benchmark_save',
        'play_tick', 'getsysvar_time', 'vdp_getKeyCode', 'hs_load', 'start_game',
        'av_resident_upload', 'av_resident_release', 'av_text_resident_init_exclusive',
        'av_text_resident_init', 'av_text_field_write', 'av_text_glyph')}

    @PROBE
    def probe(pc, sp, cycles):
        if not called(pc, sp):
            return
        name = names[pc]
        calls[name] += 1
        if name == 'av_text_resident_init_exclusive':
            banks.append(read(sp+3) + 16)
        elif name == 'av_resident_upload' and local and calls[name] == 100:
            ram[sp+9:sp+12] = word(0)  # real pre-header length rejection
        elif name == 'av_text_field_write':
            if len(banks) != 4 or any(ram[b+8] != 2 for b in banks):
                errors.append('text before READY')
        elif name == 'puts':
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
        if data.startswith(VDP_GP):
            if calls['av_vdp_request'] != fail_gp:
                ram[SYSVARS+0x37] = data[3]
            elif mismatch:
                ram[SYSVARS+0x37] = data[3]+1
            else:
                ram[SYSVARS:SYSVARS+3] = word(read(SYSVARS)+120)
        elif data == VDP_FENCE:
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
    assert not errors and not calls['av_vdp_cursor'] and not calls['av_text_resident_init']
    assert calls['av_vdp_request'] == sum(d.startswith(VDP_GP) for d in blocks)
    assert all(flags == 0x10 for _, flags, _ in fences)
    assert blocks[0] == VDP_ENTER and blocks[-1] == VDP_LEAVE
    first = fences[0][0] if fences else len(blocks)-1
    uploads = blocks[5:425]
    assert len(uploads) == 140*3
    for reset, header, data in zip(uploads[::3], uploads[1::3], uploads[2::3]):
        assert reset == header[:5] + b'\x02' and header[:3] == b'\x17\0\xa0'
        assert header[5] == 0 and int.from_bytes(header[6:], 'little') == len(data)
    count = 99 if local else fail_gp*47 if 0 < fail_gp <= 4 else 188
    font_uploads(blocks[425:first], count, initial_gp)
    assert calls['av_text_glyph'] == calls['av_resident_upload'] == count + local
    shapes = [clear(i) for i in (*range(5000, 5009), *range(5010, 5138), 5140, 5141, 5142)]
    assert Counter(uploads[::3]) == Counter(shapes)
    if local or 0 < fail_gp <= 4:
        assert not submissions and rc == 2
        assert not any(calls[k] for k in ('hs_load', 'start_game', 'getsysvar_time', 'vdp_getKeyCode',
                                         'play_tick', 'benchmark_frame', 'benchmark_save', 'av_text_field_write'))
        if local:
            assert blocks[first+1:-1] == font_cleanup(count, initial_gp=initial_gp) + shapes
            assert all(not ram[b+8] for b in banks) and messages == [b'AGONOIDS: VDP error']
            return rc, blocks
        assert not fences and not calls['av_resident_release']
    last = fences[-1][0] if fences else first
    frames = blocks[first+1:last]
    assert list(map(len, frames)) == submissions[int(reject):]
    assert all(packet.endswith(b'\x17\0\xc3') for packet in frames)
    assert len(submissions) == (3 if len(fences) == 2 else 0)
    if benchmark:
        assert calls['play_tick'] == calls['benchmark_frame'] == (2 if len(fences) == 2 else 0)
        if frames:
            assert b'DONE' in frames[-1]
    if fail_gp:
        assert rc == 2 and ram[addr['transport']+7] == (3 if mismatch else 2)
        assert messages == [b'AGONOIDS: VDP error' if mismatch else b'AGONOIDS: VDP timeout']
        failed = banks[fail_gp-1 if fail_gp <= 4 else 4-fail_gp]
        assert ram[failed+8] == 5  # TRANSPORT, even after the last CLEAR
        if fail_gp > 4:
            assert blocks[last+1:-1] == font_cleanup(count, fail_gp, initial_gp)
        assert blocks[-2] == VDP_GP + bytes([(initial_gp + fail_gp) & 255])
    elif rc:
        assert rc == 2 and messages == [b'AGONOIDS: VDP timeout']
        assert ram[addr['transport']+7] == 2  # AV_VDP_TIMEOUT survives leave
        assert blocks[last+1:] == [VDP_LEAVE]
        for name in ('getsysvar_time', 'vdp_getKeyCode', 'play_tick', 'benchmark_frame',
                     'benchmark_save', 'av_vdp_send', 'av_vdp_init'):
            assert calls[name] == fences[-1][2][name]
    else:
        assert not messages and blocks[last+1:-1] == font_cleanup(count, initial_gp=initial_gp) + shapes
        assert all(not ram[b+8] for b in banks)
    return rc, blocks


if __name__ == '__main__':
    ok = (0, True)
    normal = session([ok, ok])
    # A fresh load inherits MOS's last GP byte, not the game's BSS.
    restarted = session([ok, ok], initial_gp=ram[SYSVARS+0x37])
    assert restarted[0] == 0 and ram[SYSVARS+0x37] == 16
    assert [d for d in normal[1] if not d.startswith(VDP_GP)] == [
        d for d in restarted[1] if not d.startswith(VDP_GP)]
    assert normal[0] == 0 and session([(119, True), ok]) == normal
    assert session([ok, ok], benchmark=True)[0] == 0
    assert session([ok, ok], reject=True)[0] == 0
    assert session([(120, False)], benchmark=True)[0] == 2
    assert session([(120, True)])[0] == 2
    assert session([ok, (121, True)], benchmark=True)[0] == 2
    # No VBlanks, no answer: only the finite poll budget can end the wait.
    assert session([(0, False)])[0] == 2
    assert session([ok, (0, False)])[0] == 2
    for bench in (False, True):
        session([ok], bench, local=True)
        session([], bench, fail_gp=3)
        session([], bench, fail_gp=3, mismatch=True)
        session([], bench, fail_gp=4, mismatch=True)
        session([ok, ok], bench, fail_gp=6, mismatch=True)
        session([ok, ok], bench, fail_gp=8)
    print('PASS: VDP setup, packets, deadlines, stalled clock, cleanup and leave')
