#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the linked arcade state machine with MOS/GPIO and FatFS fixtures."""
import ctypes as ct
from pathlib import Path
from struct import pack, unpack_from

from audio_test import load, release
from benchmark_csv_test import PROBE, minimum, probe_hook, watch
from benchmark_test import CLOCK, SWAP, state_bytes
from cpu import ram, read, word
from font_test import ids
from game_trace import HOOK, VDP_AUDIO, VDP_LEAVE, called, run_game
from highscore_test import Card, HIS, LEGACY, table
from input_test import controls, FIRE, IDLE

TITLE, SCORES, PLAY, GAMEOVER, INITIALS, DEMO = range(6)
PAGE, LIMIT = 600, 1800
SPACE, JOY1, JOY2 = (0, 0, ' '), (FIRE, 0, ''), (0, FIRE, '')
ROOT = Path('..')


def run(dev, count, args=(), *, schedule=None, edit=None, start=1, root=ROOT):
    a, _, _ = load(root, dev)
    card = Card({HIS: LEGACY})
    names = {a[k]: k for k in (*card.functions, 'av_rng_seed', 'av_scores_rank', 'hs_insert')}
    pages, states, packets, wire, seeds, errors = [], [], [], [], [], []
    clocks = 0

    @CLOCK
    def clock():
        nonlocal clocks
        clocks += 1
        if clocks == 1:
            return 42  # title
        # All first manual starts see the same poll time regardless of phase.
        tick = 0 if clocks == 2 else len(pages)+1
        return (0x12345678 + 2*(tick-start)) & 0xffffffff

    @PROBE
    def probe(pc, sp, cycles):
        if not called(pc, sp):
            return
        name = names[pc]
        try:
            if name == 'av_rng_seed':
                seeds.append((len(pages), read(sp+3) == a['rng'], read(sp+6, 2)))
            elif name in card.functions:
                assert not pages
                card.io(name, sp, pc)
            else:
                raise AssertionError(name)
        except Exception as exc:
            errors.append(exc)

    @HOOK
    def frame(sp, cycles):
        try:
            screen, age = read(a['screen']), read(a['age'])
            opt = a['options']
            pages.append((screen, age, read(a['rng'], 4), read(a['title_rng'], 4),
                          bytes(ram[opt:opt+22]), read(a['active_port']), ram[a['auto_used']]))
            assert table(a) == [(b'AAA', 900), (b'BBB', 800), (b'CCC', 700)]
            p, n = read(sp+3), read(sp+6)
            assert p == a['cmd'] and n <= 4096
            packets.append(bytes(ram[p:p+n]))
            if screen in (PLAY, DEMO):
                states.append(state_bytes(a, age, 0))
            if schedule:
                controls(a['getJoystickButtons'], *schedule.get(len(pages)+1, IDLE))
            if edit:
                edit(a, len(pages))
        except Exception as exc:
            errors.append(exc)

    for pc in names:
        watch[pc] = 1
    minimum.value = 0xaff00
    probe_hook.value = ct.cast(probe, ct.c_void_p).value
    try:
        auto = any(s.startswith('--auto=') for s in args)
        rc = run_game(a, ['agonoids', *args], count, frame, None, 0xffffff,
                      None if auto else clock, wire=lambda d: wire.append((len(pages), d)))
    finally:
        probe_hook.value = None
        for pc in names:
            watch[pc] = 0
    assert not errors, errors[:2]
    assert rc & 0xffffff == 0 and len(pages) == count and wire[-1][1] == VDP_LEAVE
    assert card.files == {HIS: LEGACY} and card.path is None
    assert all(p.startswith(b'\x10') and p.endswith(SWAP) for p in packets)
    audio = [(i, d) for i, d in wire if d.startswith(VDP_AUDIO)]
    if '--no-sound' in args:
        assert not audio
    else:
        assert [d for i, d in audio if i == count] == release(10)[:-1]
    return pages, states, packets, seeds, audio


def scores_prompt(packet):
    """Use the exact SCORES glyph positions for the current aspect ratio."""
    text = 'FIRE OR SPACE TO START'.replace(' ', '')
    prompt = packet[-len(SWAP)-3-12*len(text):-len(SWAP)]
    assert prompt[:3] == b'\x12\0\2'  # white
    font = ids(False)
    for i, c in enumerate(text):
        x, y, glyph = unpack_from('<2xHH3xH', prompt, 3+12*i)
        assert y == 398 and font[glyph] == (20, c)
        if not i:
            assert x in (124, 173)  # 4:3 or 16:9
    return prompt


def cycle(dev):
    period = 2*PAGE+LIMIT
    pages, states, packets, seeds, audio = run(dev, period*2, ['--sound'])
    assert seeds == [(0, False, 42), (1199, True, 123), (4199, True, 123)]
    assert states[:LIMIT] == states[LIMIT:] and len(states) == 2*LIMIT
    assert not any(0 < i < len(pages) and pages[i-1][0] == DEMO for i, _ in audio)
    for offset in (0, period):
        start = offset+2*PAGE-1
        assert pages[offset+PAGE-2][:2] == (TITLE, PAGE-1)
        assert pages[offset+PAGE-1][:2] == (SCORES, 0)
        assert pages[start-1][:2] == (SCORES, PAGE-1)
        prompt = scores_prompt(packets[start-1])
        for age in range(LIMIT):
            page = pages[start+age]
            assert page[:2] == (DEMO, age) and page[3] == pages[start-1][3]
            assert (prompt in packets[start+age]) == (age % 60 < 30)
        end = pages[start+LIMIT]
        assert end[:3] == (TITLE, 0, 0) and end[4] == pages[0][4]
        assert end[3] != pages[start][3]
    print('Development' if dev else 'Release', 'two cycles, peak stack', 0xaff00-minimum.value)


def skip_pages(a, i):
    if i <= 2 and read(a['screen']) in (TITLE, SCORES):
        ram[a['age']:a['age']+3] = word(PAGE-1)


def starts(dev):
    # Accelerate only the menu waits. Hold the start input across PLAY,
    # release it and press again; only the last press should fire.
    for args, seed in [(['--sound'], 0x444c),
                       (['--no-sound', '--seed=19', '--aspect=16:9', '--lives=5',
                          '--start-wave=4', '--auto-timing=slow', '--no-ufo', '--no-hyperspace-down'], 19)]:
        reference = None
        for tick, phase in [(2, TITLE), (3, SCORES), (75, DEMO)]:
            for fire, port in [(SPACE, 1), (JOY1, 1), (JOY2, 2)]:
                keys = {tick: fire, tick+1: fire, tick+3: fire}
                if phase == DEMO:
                    keys[10] = (1, 2, 'atd')  # no manual control or toggles in DEMO
                pages, states, packets, seeds, audio = run(
                    dev, tick+3, args, start=tick, schedule=keys, edit=skip_pages)
                assert pages[tick-2][0] == phase and pages[tick-1][:2] == (PLAY, 0)
                assert pages[-1][4:] == (pages[0][4], port, 0)
                assert seeds[-1] == (tick-1, True, seed)
                if phase == DEMO:
                    prompt = scores_prompt(packets[1])
                    for age, packet in enumerate(packets[2:tick-1]):
                        assert (prompt in packet) == (age % 60 < 30)
                    assert prompt not in packets[tick-1]
                if reference is None:
                    reference = states[-4:]
                assert reference == states[-4:]
                # First shot's life in the 915-byte v2 state.
                assert [s[476+12] for s in reference] == [0, 0, 0, 89]
                if '--sound' in args:
                    assert any(i == tick+2 and d[3:5] == b'\0\0' for i, d in audio)


def exits(dev):
    def collision(a, i):
        skip_pages(a, i)
        if i == 4:
            # Last life, unshielded, with a large rock at the ship.
            ram[a['lives']:a['lives']+3] = word(1)
            ram[a['ships']+18] = 0
            rock = a['rocks']
            ram[rock:rock+15] = pack('<iihhBBB', 320*256, 240*256, 0, 0, 1, 0, 0)

    pages, *_ = run(dev, 6, ['--sound'], edit=collision)
    assert [p[0] for p in pages] == [TITLE, SCORES, DEMO, DEMO, TITLE, TITLE]
    assert pages[-1][2] == 0 and pages[-1][4] == pages[0][4]
    # run_game supplies Esc after the last requested frame. Check shutdown
    # even with the regular audio channels still owned during the silent demo.
    pages, *_ = run(dev, 50, ['--sound', '--aspect=16:9'], edit=skip_pages)
    assert pages[-1][0] == DEMO

    def previous_game(a, i):
        if i == 4:
            ram[a['screen']:a['screen']+3] = word(GAMEOVER)
            ram[a['age']:a['age']+3] = word(119)
        if i == 5:
            ram[a['age']:a['age']+3] = word(PAGE-1)

    pages, states, _, seeds, _ = run(dev, 120, ['--no-highscore', '--no-sound'],
                                    schedule={2: JOY2, 120: SPACE}, edit=previous_game, start=2)
    assert seeds == [(0, False, 42), (1, True, 0x444c), (5, True, 123)]
    assert pages[5][0] == DEMO and pages[-1][0] == PLAY and pages[-1][5] == 2
    # Compare against a restart without the intervening demo.
    other, normal, *_ = run(dev, 6, ['--no-highscore', '--no-sound'],
                           schedule={2: JOY2, 6: SPACE}, edit=previous_game, start=2)
    assert pages[-1][2] == other[-1][2] and states[-1] == normal[-1]


def autostarts(dev):
    def end_round(a, i):
        if i == 60:
            ram[a['screen']:a['screen']+3] = word(GAMEOVER)
            ram[a['age']:a['age']+3] = word(0)

    for mode, value in enumerate(('evade', 'fire', 'full'), 1):
        args = ['--auto='+value, '--sound']
        if value == 'fire':
            args.append('--seed=123')
        pages, _, _, seeds, _ = run(dev, 200, args, edit=end_round)
        assert [p[0] for p in pages] == [PLAY]*60+[GAMEOVER]*119+[PLAY]*21
        assert pages[0][4] == pages[-1][4] and pages[0][4][15] == mode
        assert seeds == ([(0, True, 123), (179, True, 123)] if value == 'fire'
                         else [(0, True, 12345)])


if __name__ == '__main__':
    for development in (False, True):
        autostarts(development)
        starts(development)
        exits(development)
        cycle(development)
    print('PASS: cycle, start prompt, manual starts, rearming, RNG, scores, audio and Esc')
