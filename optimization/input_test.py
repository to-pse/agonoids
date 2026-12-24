#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Drive the linked interactive game through its GPIO and MOS bitmap."""
import ctypes as ct
from collections import Counter

from benchmark_csv_test import PROBE, probe_hook, watch
from benchmark_test import called
from cpu import ram, read
from game_trace import HOOK, KEYMAP, load_game, run_game

UP, DOWN, LEFT, RIGHT, FIRE, FIRE2 = 1, 2, 4, 8, 16, 32
IDLE = (0, 0, '')


def controls(joy, port1, port2, keys):
    raw = 0xffff
    for port, shift in ((port1, 1), (port2, 0)):
        for i, bit in enumerate((0, 2, 4, 6, 12, 14)):
            if port & (1 << i):
                raw &= ~(1 << (bit + shift))
    ram[joy+1:joy+3] = raw.to_bytes(2, 'little')  # LD HL,raw in the GPIO stub
    ram[KEYMAP:KEYMAP+16] = bytes(16)
    for key, row, mask in [('U',7,2), ('D',5,2), ('L',3,2), ('R',15,2),
                           (' ',12,4), ('a',8,2), ('t',4,8), ('d',6,4)]:
        if key in keys:
            ram[KEYMAP+row] = mask


def play(sequence, initial=IDLE):
    addr, _, _ = load_game('adl')
    names = {addr[k]: k for k in ('getJoystickButtons', 'av_input_read',
                                  'mos_getkbmap', 'resetJoysticks')}
    calls = Counter()
    frames = []
    samples = iter([initial, *sequence])

    @PROBE
    def probe(pc, sp, cycles):
        if not called(pc, sp):
            return
        calls[names[pc]] += 1
        if pc == addr['getJoystickButtons']:
            controls(pc, *next(samples, IDLE))

    @HOOK
    def frame(sp, cycles):
        opt = addr['options']
        frames.append((read(addr['screen']), read(addr['active_port']), read(addr['previous']),
                       ram[addr['ships']+16], read(addr['hyper_ticks']),
                       read(opt+15), read(opt+18), ram[opt]))  # mode, timing, diagnostics

    for pc in names:
        watch[pc] = 1
    probe_hook.value = ct.cast(probe, ct.c_void_p).value
    try:
        rc = run_game(addr, ['agonoids', '--seed=123', '--no-sound'],
                      len(sequence), frame, None, 0xffffff)
    finally:
        probe_hook.value = None
        for pc in names:
            watch[pc] = 0
    assert rc & 0xffffff == 0 and len(frames) == len(sequence)
    assert calls == dict(resetJoysticks=1, mos_getkbmap=1,
                         av_input_read=len(sequence)+1, getJoystickButtons=len(sequence)+1)
    return frames


def check():
    for wait, screen in [(0, 0), (600, 1)]:  # TITLE, SCORES
        for start, port in [((FIRE, 0, ''), 1), ((0, FIRE, ''), 2),
                            ((FIRE, FIRE, ''), 1), ((0, 0, ' '), 1)]:
            before, first, released = play([IDLE]*wait + [(FIRE2, FIRE2, ''), start, IDLE])[-3:]
            assert before[:3] == (screen, 1, 0)
            assert first[:4] == (2, port, FIRE, 0) and released[:4] == (2, port, 0, 0)

    held = (FIRE, 0, 'atd')
    start = (FIRE, FIRE, 'atd')  # only port 2 has a new edge
    frames = play([held, start, start, IDLE, (FIRE, LEFT | FIRE2, 'RU'),
                   (RIGHT, UP, 'D')], initial=held)
    assert frames[0][:2] == (0, 1)
    assert frames[1][:4] == (2, 2, FIRE, 0)
    assert frames[2][3] == 0 and frames[2][5:] == (0, 1, 0)
    assert frames[4][1:3] == (2, LEFT | RIGHT | UP)
    assert frames[5][1:3] == (2, UP | DOWN) and frames[5][4] == 14

    toggle = (0, 0, 'atd')
    frames = play([(0, 0, ' ')] + [toggle, toggle, IDLE]*4)
    for i, expected in enumerate([(1, 2, 1), (2, 0, 0), (3, 1, 1), (0, 2, 0)]):
        assert all(f[5:] == expected for f in frames[1+3*i:4+3*i])


if __name__ == '__main__':
    check()
    print('PASS: input sampling, port selection, holds, opposite directions and A/T/D edges')
