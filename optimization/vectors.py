#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Generate fixed, untimed inputs plus independent integer oracles."""
from pathlib import Path

N = 128
NAMES = ("field", "mixed", "xmiss", "ymiss", "close", "seams")


def stream(seed):
    while True:
        seed = (1664525 * seed + 1013904223) & 0xffffffff
        yield seed >> 8


def classify(a, b, r):
    # Round absolute distances first. Never use Python // on negative deltas.
    dx, dy = [abs(u-v) // 256 for u, v in zip(a, b)]
    x, y = min(dx, 640-dx), min(dy, 480-dy)
    if x > r:
        return 0
    if y > r:
        return 1
    return 2 if x*x+y*y > r*r else 3


def workload(name):
    rng = stream(0xc0111de + NAMES.index(name))

    def pick(n):
        return next(rng) % n

    for i in range(N):
        # 10 projectile/rock pairs per ship/rock and UFO/rock pair.
        rock = (28, 19, 10)[pick(3)]
        r = rock + (0 if i % 12 < 10 else 8 if i % 12 == 10 else (11, 22)[pick(2)])
        a = (pick(640*256), pick(480*256))
        b = (pick(640*256), pick(480*256))
        if name != "field":
            def near():
                return pick(2*r+1)-r
            x, y = near(), near()
            if name == "xmiss" or (name == "mixed" and i % 4 < 2):
                x = r + 1 + pick(319-r)
            elif name == "ymiss" or (name == "mixed" and i % 4 == 2):
                y = r + 1 + pick(239-r)
            if name == "seams":
                # Both axes cross an edge, yet the folded distances pass the box.
                a = (0, 0)
                x, y = 640-1-pick(r), 480-1-pick(r)
            else:
                # Keep the designed box acceptance ratio exact.
                a = (320*256, 240*256)
            b = tuple(u + v*256 + (1 if v >= 0 else -1)*pick(256)
                      for u, v in zip(a, (x, y)))
            if pick(2):
                a, b = b, a
        assert all(0 <= x < 640*256 and 0 <= y < 480*256 for x, y in (a, b))
        yield a, b, r, classify(a, b, r)


def scalars(w):
    half = 1 << (w-1)
    rng = stream(0x256 + w)
    xs = [-half, -half+1, -1025, -1024, -1023, -513, -512, -511,
          -257, -256, -255, -2, -1, 0, 1, 2, 255, 256, 257, 1023, 1024,
          1025, half-2, half-1]
    while len(xs) < N:
        xs.append(((next(rng) << 8 | (next(rng) & 255)) % (2*half))-half)
    return xs


def literal(x):
    return "(-2147483647L-1)" if x == -(1 << 31) else f"{x}L"


def generate():
    yield f"#define N {N}"
    yield f"#define SETS {len(NAMES)}"
    yield 'static const char *const names[SETS] = {' + ','.join(f'"{n}"' for n in NAMES) + '};'
    yield 'static const Sample samples[SETS][N] = {'
    for name in NAMES:
        yield '  {'
        for a, b, r, kind in workload(name):
            yield ('    {{.x=%dL,.y=%dL},{.x=%dL,.y=%dL},%d,%d},'
                   % (*a, *b, r, int(kind == 3)))
        yield '  },'
    yield '};'
    for w in (16, 24, 32):
        yield f'static const Scalar inputs{w}[N] = {{'
        for x in scalars(w):
            u = x % (1 << w)
            q = abs(x)//256 * (-1 if x < 0 else 1)
            yield f'    {{{literal(x)},{u}UL,{q}L,{x//256}L,{u//256}UL}},'
        yield '};'


if __name__ == '__main__':
    Path('build/vectors.inc').write_text('\n'.join(generate()) + '\n')
