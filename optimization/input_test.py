#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Drive the linked interactive game through its GPIO and MOS bitmap."""
import ctypes as ct
from collections import Counter

from benchmark_csv_test import PROBE, probe_hook, watch
from benchmark_test import called, state_bytes
from cpu import ram, read, word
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


def play(sequence, initial=IDLE, *, args=(), observe=None, env=None):
    addr, _, _ = load_game('adl')
    names = {addr[k]: k for k in ('getJoystickButtons', 'av_input_read',
                                  'mos_getkbmap', 'resetJoysticks')}
    calls = Counter()
    frames = []
    samples = iter([initial, *sequence])
    # Supply a MOS ReadVar entry in spare RAM, keeping av_mos_env_read linked.
    readvar = 0x81000
    if env is not None:
        lookup = addr['av_mos_lookup_readvar']
        names[lookup], names[readvar] = 'lookup', 'readvar'
        ram[lookup:lookup+2] = b'\xaf\xc9'  # XOR A; RET
        ram[readvar:readvar+5] = b'\x21' + word(0) + b'\xc9'  # LD HL,status; RET

    @PROBE
    def probe(pc, sp, cycles):
        if pc == readvar:  # indirect call
            name, dst, actual, length, kind = (read(sp+i) for i in range(3, 18, 3))
            key = bytes(ram[name:name+64]).split(b'\0')[0]
            value = env.get(key)
            ram[pc+1] = 6 if value is None else 0  # MOS_MISSING or success
            if value is not None:
                n = min(len(value), read(length))
                ram[dst:dst+n] = value[:n]
                ram[actual:actual+3] = word(name)
                ram[length:length+3] = word(n)
                ram[kind] = 0
            return
        if not called(pc, sp):
            return
        if names[pc] == 'lookup':
            entry = read(sp+3)
            ram[entry:entry+3] = word(readvar)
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
        if observe:
            observe(addr, len(frames))

    for pc in names:
        watch[pc] = 1
    probe_hook.value = ct.cast(probe, ct.c_void_p).value
    try:
        rc = run_game(addr, ['agonoids', '--seed=123', '--no-sound', *args],
                      len(sequence), frame, None, 0xffffff)
    finally:
        probe_hook.value = None
        for pc in names:
            watch[pc] = 0
    assert rc & 0xffffff == 0 and len(frames) == len(sequence)
    assert calls == dict(resetJoysticks=1, mos_getkbmap=1,
                         av_input_read=len(sequence)+1, getJoystickButtons=len(sequence)+1)
    return frames


def hyperspace(port):
    def stick(bits, other=0):
        return (bits, other, '') if port == 1 else (other, bits, '')

    def trace(buttons, *, args=(), collision=False, env=None):
        states = []

        def capture(a, tick):
            states.append(state_bytes(a, tick, 0))
            if collision and tick == 24:
                # Force a real respawn while the jump button is still held.
                ship, rock = a['ships'], a['rocks']
                ram[rock:rock+15] = bytes(ram[ship:ship+8]) + bytes(4) + b'\1\0\0'

        frames = play([stick(FIRE), IDLE, *buttons], args=args, observe=capture, env=env)
        assert all(f[:2] == (2, port) for f in frames)
        return frames[2:], states[2:]

    down, second, both = map(stick, (DOWN, FIRE2, DOWN | FIRE2))
    # Keep holding past cooldown, release both, then jump again.
    def twice(held, again):
        return trace([*held, IDLE, again] + [IDLE]*16)

    reference = twice([down]*186, down)
    frames, states = reference
    assert [i for i, f in enumerate(frames) if f[4] == 14] == [0, 187]
    assert all(f[3] == 0 for f in frames)
    # All 915 bytes including RNG, jump timers, ship, shots and particles.
    assert twice([second]*186, second) == reference
    assert twice([both]*186, second) == reference
    assert twice([down]*181 + [second, both, down, second, down], second) == reference
    assert twice([(0, 0, 'D')]*186, down) == reference
    assert trace([stick(0, FIRE2)]*20) == trace([IDLE]*20)

    off, on = '--no-hyperspace-down', '--hyperspace-down'
    idle, jump = trace([IDLE]), trace([down])
    assert trace([down], args=[off]) == idle
    assert trace([down], args=[off, on]) == jump
    assert trace([down], args=[on, off]) == idle
    for turn in (LEFT, RIGHT):
        diagonal = stick(DOWN | turn)
        assert trace([diagonal]*8, args=[off]) == trace([stick(turn)]*8)
        assert trace([diagonal])[0][0][4] == 14
    assert trace([stick(DOWN | FIRE)], args=[off]) == trace([stick(FIRE)])
    assert trace([stick(DOWN, FIRE2 | DOWN)], args=[off]) == idle
    assert trace([second], args=[off]) == jump
    # Hold the masked direction throughout. Switching between active sources
    # cannot rearm the shared edge, but releasing both still can.
    cursor = (*down[:2], 'D')
    assert trace([both]*181 + [cursor]*5 + [down, cursor] + [down]*16, args=[off]) == reference
    disabled, _ = trace([down, IDLE, second, IDLE, cursor], args=['--no-hyperspace', on])
    assert all(f[4] == 0 for f in disabled)

    name = b'AgonVec$HyperspaceDown'
    for value in (b'on', b'', b'bad', b'offx', None):
        assert trace([down], env={name: value}) == jump
    assert trace([down], env={name: b'off'}) == idle
    assert trace([down], env={name: b'off'}, args=[on]) == jump
    assert trace([down], env={name: b'on'}, args=[off]) == idle

    # A press during cooldown is consumed, not queued until it expires.
    blocked, _ = trace([second, IDLE] + [IDLE]*20 + [second]*165)
    assert [i for i, f in enumerate(blocked) if f[4] == 14] == [0]
    disabled, _ = trace([second]*20, args=['--no-hyperspace'])
    assert all(f[4] == 0 for f in disabled)
    # A jump takes priority over a shot, as it does on a one-button stick.
    combo = trace([stick(FIRE | FIRE2)]*18)
    assert combo == trace([stick(FIRE | DOWN)]*18)
    assert combo[0][0][3:5] == (0, 14) and combo[0][-1][3] > 0

    respawn = trace([second]*25 + [IDLE, second], collision=True)
    assert respawn == trace([down]*25 + [IDLE, down], collision=True)
    frames, states = respawn
    assert states[22][18:21] == b'\2\0\0'  # lives after collision
    assert [i for i, f in enumerate(frames) if f[4] == 14] == [0, 26]


def check():
    for wait, screen in [(0, 0), (600, 1), (1200, 5)]:  # TITLE, SCORES, DEMO
        for start, port in [((FIRE, 0, ''), 1), ((0, FIRE, ''), 2),
                            ((FIRE, FIRE, ''), 1), ((0, 0, ' '), 1)]:
            before, first, released = play([IDLE]*wait + [(FIRE2, FIRE2, ''), start, IDLE])[-3:]
            assert before[:3] == (screen, 1, 0)
            assert first[:4] == (2, port, FIRE, 0) and released[:4] == (2, port, 0, 0)
        for port in (1, 2):
            held = (FIRE2, 0, '') if port == 1 else (0, FIRE2, '')
            start = (FIRE | FIRE2, 0, '') if port == 1 else (0, FIRE | FIRE2, '')
            before, first, jump = play([IDLE]*wait + [held, start, start])[-3:]
            assert before[:3] == (screen, 1, 0)
            assert first[:5] == (2, port, FIRE, 0, 0)
            assert jump[:5] == (2, port, FIRE | DOWN, 0, 14)

    for port in (1, 2):
        hyperspace(port)

    held = (FIRE, 0, 'atd')
    start = (FIRE, FIRE, 'atd')  # only port 2 has a new edge
    frames = play([held, start, start, IDLE, (FIRE, LEFT | FIRE2, 'RU'),
                   (RIGHT, UP, 'D')], initial=held)
    assert frames[0][:2] == (0, 1)
    assert frames[1][:4] == (2, 2, FIRE, 0)
    assert frames[2][3] == 0 and frames[2][5:] == (0, 1, 0)
    assert frames[4][1:3] == (2, LEFT | RIGHT | UP | DOWN) and frames[4][4] == 14
    assert frames[5][1:3] == (2, UP | DOWN) and frames[5][4] == 13

    toggle = (0, 0, 'atd')
    frames = play([(0, 0, ' ')] + [toggle, toggle, IDLE]*4)
    for i, expected in enumerate([(1, 2, 1), (2, 0, 0), (3, 1, 1), (0, 2, 0)]):
        assert all(f[5:] == expected for f in frames[1+3*i:4+3*i])


if __name__ == '__main__':
    check()
    print('PASS: input, ports, hyperspace edges and RNG, respawn, holds and A/T/D edges')
