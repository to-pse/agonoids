#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Drive the linked game and scorestore, substituting only external I/O."""
import ctypes as ct

from benchmark_csv_test import PROBE, probe_hook, watch
from benchmark_test import called
from cpu import ram, read, word
from game_trace import HOOK, load_game, run_game
from input_test import controls, IDLE, FIRE, FIRE2, UP, RIGHT, DOWN

HIS, BAK, TMP = (b'/agonoids.' + ext for ext in (b'his', b'bak', b'tmp'))
LEGACY = b'AGONOIDS-HIGHSCORES-1\r\nAAA,900\r\nBBB,800\nCCC,700\r\n'
V1 = b'AGONVEC-HIGHSCORES-1\nAGONOIDS\n4\nAAA,900\nBBB,800\nD&A,800\nCCC,700\nEND\n'


def string(p):
    return bytes(ram[p:p+64]).split(b'\0')[0]


class Card:
    """Single open file, byte transfers in HL and FatFS status in A."""
    functions = ('ffs_fopen', 'ffs_fread', 'ffs_fwrite', 'ffs_feof', 'ffs_ferror',
                 'ffs_fclose', 'ffs_unlink', 'ffs_rename')

    def __init__(self, files, fault=None):
        self.files = files.copy()
        self.fault = fault
        self.path = None
        self.calls = []

    def io(self, name, sp, pc):
        a, b, n = (read(sp+i) for i in (3, 6, 9))
        self.calls.append(name)
        status = 0
        if name == 'ffs_fopen':
            path = string(b)
            assert path in (HIS, BAK, TMP) and self.path is None
            if ram[sp+9] == 1:  # FA_READ
                status = 1 if self.fault == 'read' else 0 if path in self.files else 4
            else:
                assert path == TMP and ram[sp+9] == 10  # create always, write
                if self.fault == 'write':
                    status = 1
                else:
                    self.files[path] = b''
            if not status:
                self.path, self.pos = path, 0
        elif name == 'ffs_unlink':
            del self.files[string(a)]
        elif name == 'ffs_rename':
            assert string(b) not in self.files
            self.files[string(b)] = self.files.pop(string(a))
        else:
            data = self.files[self.path]
            if name in ('ffs_fread', 'ffs_fwrite'):
                if name == 'ffs_fread':
                    block = data[self.pos:self.pos+n]
                    n = len(block)
                    ram[b:b+n] = block
                else:
                    assert self.path == TMP and not data
                    self.files[TMP] = bytes(ram[b:b+n])
                self.pos += n
                ram[pc:pc+5] = b'\x21' + word(n) + b'\xc9'
                return
            if name == 'ffs_feof':
                status = int(self.pos == len(data))
            elif name == 'ffs_fclose':
                self.path = None
        ram[pc:pc+3] = bytes((0x3e, status, 0xc9))


def table(addr):
    t = addr['highscores']
    assert ram[t+3] == 10 and ram[t+4] <= 10
    p = read(t)
    return [(bytes(ram[i+4:i+7]), read(i, 4)) for i in range(p, p+7*ram[t+4], 7)]


def play(card, port, timeout=False, score=800, *, args=()):
    addr, _, _ = load_game('adl')
    names = {addr[k]: k for k in (*card.functions, 'getJoystickButtons')}
    frames, errors = [], []

    def press(button, key):
        return [(0, 0, key), (button, 0, ''), (0, button, '')][port]

    fire = press(FIRE, ' ')
    sequence = [fire, IDLE] + [IDLE]*120
    if timeout:
        # Fire 2 must neither edit initials nor postpone the idle timeout.
        sequence += [(FIRE2, FIRE2, '')]*900
    else:
        sequence += [press(UP, 'U')]*24 + [IDLE, press(RIGHT, 'R'), IDLE, press(DOWN, 'D'),
                                         IDLE, fire, IDLE, fire]
    samples = iter([IDLE, *sequence, IDLE, (0, 0, ' ')])

    @PROBE
    def probe(pc, sp, cycles):
        if not called(pc, sp):
            return
        try:
            if pc == addr['getJoystickButtons']:
                if len(frames) == 2:
                    # Enter GAMEOVER with a controlled score, then run all 120 ticks.
                    ram[addr['screen']:addr['screen']+3] = word(3)
                    ram[addr['age']:addr['age']+3] = word(0)
                    ram[addr['score']:addr['score']+4] = score.to_bytes(4, 'little')
                controls(pc, *next(samples))
            else:
                card.io(names[pc], sp, pc)
        except Exception as error:
            errors.append(error)

    @HOOK
    def frame(sp, cycles):
        frames.append((read(addr['screen']), string(addr['initials']), read(addr['highlight_rank']),
                       read(addr['save_failed']), read(addr['active_port'])))

    for pc in names:
        watch[pc] = 1
    probe_hook.value = ct.cast(probe, ct.c_void_p).value
    try:
        rc = run_game(addr, ['agonoids', '--no-sound', *args], len(sequence)+2, frame, None, 0xffffff)
    finally:
        probe_hook.value = None
        for pc in names:
            watch[pc] = 0
    assert not errors and rc & 0xffffff == 0 and card.path is None, errors
    assert all(f[0] == 3 for f in frames[2:121])
    assert frames[121][:2] == (4, b'AAA') and all(f[0] == 4 for f in frames[121:-3])
    if not timeout:
        assert [frames[i][1] for i in (122, 139, 140, 145)] == [b'BAA', b'BAA', b'CAA', b'DAA']
    assert frames[-3][0] == 1 and frames[-3] == frames[-2]
    assert frames[-1][0] == 2 and frames[-1][2:] == (0xffffff, 0, port or 1)
    return frames[-3][1:4], table(addr)


def check():
    rows = [(b'AAA', 900), (b'BBB', 800), (b'D&A', 800), (b'CCC', 700)]
    for port in (0, 1, 2):
        card = Card({HIS: LEGACY})
        assert play(card, port) == ((b'D&A', 2, 0), rows)
        assert card.files == {HIS: V1, BAK: LEGACY}
        if port:
            card = Card({HIS: LEGACY})
            assert play(card, port, args=['--no-hyperspace-down']) == ((b'D&A', 2, 0), rows)
    for files in ({HIS: b'bad', BAK: LEGACY}, {TMP: LEGACY}):
        card = Card(files)
        assert play(card, 2) == ((b'D&A', 2, 0), rows)
        assert card.files == {HIS: V1, BAK: LEGACY}
    card = Card({HIS: LEGACY}, 'write')
    assert play(card, 1) == ((b'D&A', 2, 1), rows)
    assert card.files == {HIS: LEGACY}
    card = Card({HIS: LEGACY}, 'read')
    assert play(card, 0, timeout=True) == ((b'AAA', 0, 1), [(b'AAA', 800)])
    assert card.files == {HIS: LEGACY}


if __name__ == '__main__':
    check()
    print('PASS: game qualification, initials, ties, RAM retention and score rotation')
