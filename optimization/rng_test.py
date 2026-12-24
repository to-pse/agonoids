#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the two RNG streams in the linked ADL game, with synthetic MOS I/O."""
import ctypes as ct
from pathlib import Path
from struct import pack

from audio_test import load
from benchmark_csv_test import PROBE, capture, probe_hook, watch
from benchmark_test import CLOCK, HASH_KIND, REFERENCE_HASH, state_bytes
from cpu import cpu, ram, read, word
from game_trace import HIT, HOOK, called, run_game
from input_test import FIRE, IDLE, controls

ROOT = Path('..')
LIMITS = (2, 3, 7, 9, 13, 17, 43, 60, 61, 64, 81, 100, 360, 400, 401, 480, 640, 1001)


def endpoints(dev):
    a, _, _ = load(ROOT, dev)
    # Preimages from AGONVEC tests/rng_cases.h. Check the game's signed int
    # return (including its upper ADL byte), not just the library's uint16_t.
    for x, raw in [(0x6c8f, 0), (0x6d8e, 65535)]:
        for n in LIMITS:
            p = a['rng']
            ram[p:p+4] = pack('<HH', x, 1)
            result = cpu.invoke(a['randrange'], word(n), 3) & 0xffffff
            assert result == (n-1 if raw else 0)
            assert read(p, 2) == 1 and read(p+2, 2) == ((raw-1) & 0xffff)


def session(dev, seed=None, *, start=None, time=0, resume=None, fire=(0, 0, ' '),
            sound=False, wide=False, resume_game=None):
    """Observe actual seed and bounded calls. Accelerate only the menu waits."""
    a, _, _ = load(ROOT, dev)
    ram[a['puts']] = ram[a['fputs']] = 0xc9
    game, menu = a['rng'], a['title_rng']
    seeds, draws, pages, states = [], [], [], []
    manual = start is not None
    clocks = []

    @CLOCK
    def clock():
        # Title time, then start_clock and five polls up to the fire edge.
        # Diagnostic resets after entering PLAY sample the same tick again.
        if not manual:
            now = 2*len(clocks)
        elif len(clocks) < 2:
            now = time if not clocks else start-10
        else:
            now = start + 2*(len(pages)-4)
        clocks.append(now & 0xffffffff)
        return clocks[-1]

    @PROBE
    def probe(pc, sp, cycles):
        if called(pc, sp):
            stream, value = read(sp+3), read(sp+6, 2)
            if pc == a['av_rng_seed']:
                seeds.append((len(pages), len(draws), stream, value))
            else:
                draws.append((stream, value, read(stream, 4)))

    @HOOK
    def frame(sp, cycles):
        pages.append((read(a['screen']), read(game, 4), read(menu, 4)))
        i = len(pages)
        if manual:
            controls(a['getJoystickButtons'], *(fire if i in (4, 13) else IDLE))
            if i == 2 and resume is not None:
                ram[menu:menu+4] = pack('<HH', *resume)
            if i == 13 and resume_game is not None:
                ram[game:game+4] = pack('<HH', *resume_game)
            if i <= 3:
                ram[a['age']:a['age']+3] = word(1799 if i == 3 else 599)
            if 5 <= i <= 12:
                states.append(state_bytes(a, i-5, 0))
        if i == (12 if manual else 1):
            ram[a['screen']:a['screen']+3] = word(3)  # last GAME OVER tick
            ram[a['age']:a['age']+3] = word(119)

    args = ['agonoids', '--no-highscore', '--sound' if sound else '--no-sound']
    if wide:
        args.append('--aspect=16:9')
    if seed is not None:
        args.append(f'--seed={seed}')
    if not manual:
        args.append('--auto=full')
    pcs = a['av_rng_seed'], a['av_rng_bounded']
    for pc in pcs:
        watch[pc] = 1
    probe_hook.value = ct.cast(probe, ct.c_void_p).value
    try:
        rc = run_game(a, args, 14 if manual else 2, frame, None, 0xffffff, clock) & 0xffffff
    finally:
        probe_hook.value = None
        for pc in pcs:
            watch[pc] = 0
    if seed in (0, 65536):
        assert rc == 1 and not pages and not seeds and not draws
        return
    assert rc == 0
    wave = [(game, n) for n in (401, 401, 3)*4]
    if manual:
        assert [p[0] for p in pages] == [0, 1, 5, 0]+[2]*8+[1, 2]
        assert len(clocks) == 18 and clocks[6] == start
        folded = (start & 65535) ^ (start >> 16)
        expected = [(0, 0, menu, (time & 65535) or 12345), (2, 20, game, 123),
                    (4, 52, game, seed or folded)]
        if seed is not None:
            expected.append((13, 64, game, seed))
        assert seeds == expected, seeds
        title = [(menu, n) for n in (64, 81, 640, 480)*5]
        assert [(p, n) for p, n, _ in draws] == title+wave+title+wave*2
        assert pages[0][1] == pages[1][1] == pages[3][1] == 0
        expected = pages[0][2] if resume is None else resume[0] + (resume[1] << 16)
        assert draws[32][2] == expected
        assert all(p[2] == pages[3][2] for p in pages[4:])
        if resume_game is not None:
            assert draws[64][2] == resume_game[0] + (resume_game[1] << 16)
        elif seed is None:
            assert draws[64][2] == pages[12][1] == pages[11][1] != draws[52][2]
        else:
            assert draws[52:64] == draws[64:]
        return draws[:20], states
    assert [p[0] for p in pages] == [2, 2]
    assert seeds == ([(0, 0, game, 12345)] if seed is None else [(0, 0, game, seed), (1, 12, game, seed)])
    assert [(p, n) for p, n, _ in draws] == wave*2
    if seed is None:
        assert draws[12][2] == pages[0][1] != draws[0][2]
    else:
        assert draws[:12] == draws[12:]
    return draws[:12]


def streams(dev):
    endpoints(dev)
    for invalid in (0, 65536):
        session(dev, invalid)
    first = session(dev, 1)
    assert first == session(dev, 1) and first != session(dev, 65535)
    assert first[0][2] == 0x12bc1f80  # seed 1 after the seven internal steps
    default = session(dev)
    assert default == session(dev, 12345)


def manual_starts(dev):
    tick = 0x12345678
    title, game = session(dev, start=tick)
    assert (title, game) == session(dev, start=tick)
    assert (title, game) == session(dev, start=tick, time=0x10000, fire=(FIRE, 0, ''))
    assert (title, game) == session(dev, start=tick, time=12345, resume=(0, 1), fire=(0, FIRE, ''))
    changed, same = session(dev, start=tick, time=42, resume=(1, 0))
    assert title != changed and game == same
    assert (changed, same) == session(dev, start=tick, time=0x1002a)
    for words in ((0, 1), (1, 0)):
        session(dev, start=tick, resume_game=words)
    assert session(dev, start=tick, sound=True)[1] == game
    assert session(dev, start=tick, wide=True)[1] == game
    assert session(dev, 0x444c, start=0)[1] == session(dev, 0x444c, start=1)[1] == game
    # Compare the actual bodies, not just the two state words.
    for other in (tick+2, tick ^ 0x80000000):
        same_title, different = session(dev, start=other)
        assert same_title == title and game[0][56:476] != different[0][56:476]
    assert session(dev, start=0)[1] == session(dev, start=0xffffffff)[1]
    assert session(dev, start=0xffff)[1] == session(dev, 65535, start=0)[1]


def targeting():
    """Force each spread band, including those absent from W1 and W10."""
    a, _, _ = load(ROOT)
    ram[a['puts']] = 0xc9
    levels = (1, 4, 7, 10, 10)
    requests = []

    @HIT
    def tick(sp):
        if not called(a['play_tick'], sp):
            return
        i = len(requests)
        requests.append([])
        ram[a['level']:a['level']+3] = word(levels[i])
        ram[a['ufo']:a['ufo']+15] = pack('<iihhBBB', 320*256, 150*256, 0, 0, 1, i < 4, 0)
        for timer in ('ufo_turn', 'ufo_fire'):
            ram[a[timer]:a[timer]+3] = word(1)

    @PROBE
    def probe(pc, sp, cycles):
        if requests and called(pc, sp):
            requests[-1].append(read(sp+6, 2))

    @HOOK
    def frame(sp, cycles):
        pass

    pc = a['av_rng_bounded']
    watch[pc] = 1
    probe_hook.value = ct.cast(probe, ct.c_void_p).value
    try:
        args = ['agonoids', '--benchmark=5', '--auto=off', '--no-benchmark-csv']
        rc = run_game(a, args, 6, frame, tick, a['play_tick']) & 0xffffff
    finally:
        watch[pc] = 0
        probe_hook.value = None
    assert rc == 0
    assert requests == [[3, 60, 64, n, 43] for n in (17, 13, 9, 7)] + [[3, 60, 64, 61]]


def benchmark(wave, wide, sound):
    states = []

    def observe(a, sections, event, clocks):
        if event == 'step' or (event == 'frame' and ram[a['cmd']] == 4):
            states.append(state_bytes(a, len(states), 0))

    args = [f'--benchmark=w{wave}', '--aspect=16:9' if wide else '--aspect=4:3']
    if sound:
        args.append('--sound')
    _, row, _, _, _, digest = capture(args, loader=lambda _: load(ROOT), observe=observe)
    assert len(states) == 3601 and row['ao_game_overs'] == '0'
    assert row['end_hash_kind'] == HASH_KIND and digest == REFERENCE_HASH[wave]
    assert int(row['end_hash']) == int(digest, 16)
    assert row['aspect_render'] == ('16:9' if wide else '4:3')
    assert row['sound'] == ('ON' if sound else 'OFF')
    assert row['reference'] == ('MODIFIED' if wide or sound else 'REFERENCE')
    return states


if __name__ == '__main__':
    for dev in (False, True):
        streams(dev)
        manual_starts(dev)
    targeting()
    for wave in (1, 10):
        reference = benchmark(wave, False, False)
        for wide, sound in ((False, True), (True, False), (True, True)):
            assert benchmark(wave, wide, sound) == reference
        print(f'W{wave} {REFERENCE_HASH[wave]}: 3600 identical steps across aspect and sound')
    print('PASS: game and title streams, limits, seeds, restarts and v2 hashes')
