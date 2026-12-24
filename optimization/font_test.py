#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare the actual resident programs and linked game's packets with I11a."""
import ctypes as ct
from hashlib import sha256
from pathlib import Path
import sys

from benchmark_csv_test import capture
from cpu import cpu, ram, read, word
from game_trace import HOOK, KEYMAP, SYSVARS, VDP_GP, load_game, load_image, mos_write, run_game
from vdp_test import clear, font_cleanup, font_uploads

HEIGHTS = (12, 20, 32, 48)
INITIALS = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .-!?*&'
OLD = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .-!?*/:^&'
NEW = '0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.-!?*/:^&,;'
SHAPES = {*range(5000, 5009), *range(5010, 5138), 5140, 5141, 5142}
REFERENCE = Path.home() / 'agonoids-referenzen/I01-I11a/originale/agonoids-12.AX0OL2SH/i11a'

# The archive contains the BIN and map, not main.o. Only use these local
# nm offsets for the exact archived Development image below.
SYMBOLS = """00002a49 t _play_tick
00000000 d _rng
00000015 b _transport
0000001d b _cmd
0000106d b _over
00001072 b _rocks
00001216 b _shots
00001252 b _parts
00001342 b _ufo
00001351 b _enemy
000013ab b _ufo_wait
000013ae b _score
000013b2 b _bonus
000013b6 b _lives
000013b9 b _level
000013bc b _hyper_down
000013bf b _autopilot
000013d8 b _hyper_cool
000013db b _hyper_ticks
000013de b _ships
00001404 b _wave_mass
00001407 b _screen
0000140a b _age
000014c7 b _ufo_fire
000014ca b _ufo_turn"""


def original(variant, graphics=False):
    base = REFERENCE / 'bin-development'
    assert variant == 'adl'
    for ext, digest in [('bin', '3d6e357e60011e599f0ed91997b5a0f85bc805b0d0779062f8a4fb54c14ca71a'),
                        ('map', '6d0fee3254e5b5c5bf7a68482edf3183a5164d016500218db096fc497b74d0b0')]:
        assert sha256((base / ('agonoids.' + ext)).read_bytes()).hexdigest() == digest
    return load_image(base, SYMBOLS, graphics)


def ids(old):
    result = {}
    for s, height in enumerate(HEIGHTS):
        for i, char in enumerate(NEW):
            if old:
                i = 46*s + OLD.index(char) if char in OLD else 184 + 2*s + ',;'.index(char)
            else:
                i += 47*s
            result[5200+i] = (height, char)
    assert len(result) == 188 and not SHAPES.intersection(result)
    return result


def programs(blocks, old):
    if old:
        assert len(blocks) == 564 and sum(map(len, blocks)) == 9664
        pairs = []
        for reset, header, data in zip(blocks[::3], blocks[1::3], blocks[2::3]):
            assert reset == header[:5]+b'\2' and header[5:] == b'\0'+word(len(data))[:2]
            pairs.append((reset, data))
    else:
        font_uploads(blocks, 188)
        pairs = [(blocks[i][:6], blocks[i+1]) for i in range(len(blocks)) if len(blocks[i]) == 14]
    names = ids(old)
    glyphs = {}
    for reset, data in pairs:
        i = int.from_bytes(reset[3:5], 'little')
        assert reset == clear(i) and data[::6] == b'\x19'*(len(data)//6)
        glyphs[names[i]] = data
    assert len(pairs) == len(glyphs) == 188
    return glyphs


def compare_glyphs(before, after):
    for (height, char), data in before.items():
        if height in (12, 20) and char in ',;':
            p = 6 if char == ',' else 12
            assert data[p:p+6] == b'\x19\0\0\0\0\0'
            data = data[:p]+data[p+6:]
        assert data == after[height, char], (height, char)


def translate(packet, mapping):
    """Parse command boundaries. Change only a known font CALL operand."""
    if packet.startswith(b'\x04\x0c'):  # DONE is an opaque byte-for-byte comparison
        return packet
    out = bytearray(packet)
    p = 0
    while p < len(packet):
        if packet[p] == 16:
            p += 1
        elif packet[p] == 18:
            p += 3
        elif packet[p] == 25:
            p += 6
        elif packet[p] == 5:  # VDU 5, MOVE, ASCII diagnostics, VDU 4
            assert packet[p+1:p+3] == b'\x19\4'
            p = packet.index(4, p+7)+1
        elif packet[p:p+3] == b'\x17\0\xc3':
            p += 3
        else:
            assert packet[p:p+3] == b'\x17\0\xa0' and packet[p+5] == 1
            i = int.from_bytes(packet[p+3:p+5], 'little')
            if i not in SHAPES:
                out[p+3:p+5] = word(mapping[i])[:2]
            p += 6
    assert p == len(out) == len(packet)
    return bytes(out)


def exercise(loader, old):
    addr, _, cmd = loader('adl', graphics=True)
    wire = []

    @HOOK
    def write(sp, cycles):
        if mos_write(addr, sp):
            p, n = read(sp+3), read(sp+6)
            data = bytes(ram[p:p+n])
            wire.append(data)
            if data.startswith(VDP_GP):
                ram[SYSVARS+0x37] = data[3]

    def call(name, *args):
        raw = b''.join(map(word, args))
        return cpu.invoke(addr[name], raw, len(raw)) & 0xffffff

    hook = ct.c_void_p.in_dll(cpu, 'game_frame')
    hook.value = ct.cast(write, ct.c_void_p).value
    try:
        call('av_vdp_init', addr['transport'])
        display = 0x81000
        ram[display] = 0  # av_display.wide = false
        call('vectorfont_init', *([] if old else [addr['transport'], display]))
        glyphs = programs(wire, old)
        wire.clear()
        named = {v: k for k, v in ids(old).items()}
        packets = []
        for h, width, step in zip(HEIGHTS, (8, 13, 21, 32), (12, 18, 28, 42)):
            for text in ('', ' ', NEW, INITIALS, 'a? @', '000000', '999999', '1000000',
                         '4294967295', 'AN ARCADE SPACE GAME', 'HIGH SCORES', 'GAME OVER'):
                data = text.encode()+b'\0'
                ram[0x82000:0x82000+len(data)] = data
                w = call('vectorfont_width', h, 0x82000)
                assert w == ((len(text)-1)*step + width if text else 0)
                x = (640-w)//2 if w <= 640 else 0
                end = call('vectorfont_append', cmd, x, 18, h, 3, 0x82000)
                packet = bytes(ram[cmd:end])
                expected = b'\x12\0\3'
                for j, char in enumerate(text):
                    if char != ' ':
                        i = named[h, char if char in NEW else '?']
                        expected += b'\x19\4'+word(x+j*step)[:2]+b'\x12\0'+clear(i)[:5]+b'\1'
                assert packet == expected, (h, text)
                packets.append(packet)
        assert not wire
        call('vectorfont_shutdown')
        if old:
            assert wire == [clear(named[h, c]) for h in HEIGHTS for c in OLD+',;' if c != ' ']
        else:
            assert wire == font_cleanup(188) and sum(map(len, wire)) == 1144
        return glyphs, packets
    finally:
        hook.value = None


def snapshot(addr, sections, *, simulation=False):
    # Transport, display layout and frame bytes are checked on the wire.
    # For cross-aspect comparisons skip the shape upload scratch as well.
    p, size = sections['bss']
    assert addr['transport'] == p+21
    assert addr['cmd'] == p+29+(79 if 'layout' in addr else 0)
    d, n = sections['data']
    start = addr['cmd']+4096
    if simulation:
        assert start == addr['shape'] and start+80 == addr['over']
        start += 80
    state = ram[start:p+size]
    # Clang can place the one-byte UFO sound flag before the autopilot
    # instead of after the UFO counter. Keep its value in I11a's position.
    if addr.get('ufo_audio_active') == addr['autopilot']-1:
        flag = state.pop(addr['ufo_audio_active']-start)
        state.insert(addr['ufo_sound']+3-start-1, flag)
    return sha256(bytes(ram[d:d+n]+ram[p:p+21]+state
                        +ram[addr['options']:addr['options']+21])).digest()


def screens(loader, args=()):
    """Accelerate transitions after submission; leave packet generation intact."""
    addr, _, _ = loader('adl')
    pages = []

    @HOOK
    def frame(sp, cycles):
        p, n = read(sp+3), read(sp+6)
        screen = read(addr['screen'])
        pages.append((screen, bytes(ram[p:p+n])))
        ram[KEYMAP+12] = 4 if screen == 1 else 0  # Space on SCORES
        if screen == 0:
            ram[addr['age']:addr['age']+3] = word(599 if 'leave_demo' in addr else 479)
        elif screen == 2:
            # Last GAME OVER frames with a ten-digit score and EXTRA lives.
            ram[addr['over']] = 1
            ram[addr['screen']:addr['screen']+3] = word(3)
            ram[addr['age']:addr['age']+3] = word(118)
            ram[addr['score']:addr['score']+4] = b'\xff'*4
            ram[addr['lives']:addr['lives']+3] = word(101)

    rc = run_game(addr, ['agonoids', '--no-sound', '--diag', *args], 5, frame, None, 0xffffff)
    assert rc & 0xffffff == 0 and [s for s, _ in pages] == [0, 1, 2, 3, 4]
    return [packet for _, packet in pages]


def benchmark(loader, wave):
    states = []

    def observe(addr, sections, event, clocks):
        states.append((event, clocks, snapshot(addr, sections)))

    packets, row, output, _, stack, digest = capture(
        [f'--benchmark=w{wave}'], loader=loader, observe=observe)
    assert len(packets) == 1140 and len(states) == 4740 and states[-1][:2] == ('frame', 2279)
    assert row['steps'] == '3600' and row['ticks'] == '7594' and row['ao_game_overs'] == '0'
    assert digest == {1: '10A1CA66', 10: '1B78125C'}[wave] and int(row['end_hash']) == int(digest, 16)
    return [(n, packet) for n, _, packet in packets], row, states, output, stack


def verify():
    before, old = exercise(original, True)
    after, new = exercise(load_game, False)
    compare_glyphs(before, after)
    target = {v: k for k, v in ids(False).items()}
    mapping = {i: target[name] for i, name in ids(True).items()}
    assert [translate(d, mapping) for d in old] == new
    # Deliberately swap the 12-pixel A and B. A blanket ID mask would miss it.
    wrong = dict(mapping)
    wrong[5200], wrong[5201] = wrong[5201], wrong[5200]
    assert translate(old[2], wrong) != new[2]
    assert [translate(d, mapping) for d in screens(original)] == screens(load_game)
    for wave in (1, 10):
        a, r, s, out, d = benchmark(original, wave)
        b, t, u, result, e = benchmark(load_game, wave)
        assert s == u and out == result and list(r) == list(t)
        changed = {k for k in r if r[k] != t[k]}
        assert changed - {'game_dirty'} == {
            'game_commit', 'agonvec_version', 'agonvec_commit', 'runtime_version',
            'runtime_commit', 'build_flags', 'build_id'}
        assert [(n, translate(p, mapping)) for n, p in a] == b
        print('W', wave, t['fps'], t['fps_min'], t['fps_max'], 'stack', d, e,
              'bytes', sum(len(p) for _, p in b[:-1]), len(b[-1][1]), flush=True)


if __name__ == '__main__':
    if len(sys.argv) > 1:
        REFERENCE = Path(sys.argv[1])
    verify()
    print('PASS: I11a glyphs, MOVE/CALL, state, grouping, CSV and DONE')
