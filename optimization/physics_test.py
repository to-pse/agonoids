#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare the two SD images using linked eZ80 code and synthetic MOS I/O."""
import ctypes as ct
from hashlib import sha256
from itertools import product
from pathlib import Path
from struct import pack
from benchmark_test import check
from cpu import cpu, elapsed, ram, word
from game_trace import load_game, script_args

W, H = 640*256, 480*256
IMAGES = {'base':Path('physics/ago-base.bin'), 'adl':Path('physics/ago-n24.bin')}


def snapshot(sections):
    # All mutable main.o bytes, including inactive bodies, RNG and render buffer.
    return b''.join(ct.string_at(ct.addressof(ram)+start,n)
                    for start,n in sections.values())


def edges(variant):
    addr,sections,_ = load_game(variant,IMAGES[variant])
    for speed in range(-1024,1025):
        magnitude = abs(speed)
        decay = max(int(speed != 0),(magnitude+127)//200)
        expected = (magnitude-decay)*(-1 if speed < 0 else 1)
        assert cpu.invoke(addr['damp'],word(speed),3) & 0xffff == expected & 0xffff
    ptr = 0x80000
    costs = []
    velocities = [-32768,-3072,-1280,-1024,-500,-200,-1,0,1,200,500,1024,1280,3072,32767]
    for x,y,vx,vy in product((0,1,W//2,W-2,W-1),(0,1,H//2,H-2,H-1),velocities,velocities):
        body = pack('<iihhBBB',x,y,vx,vy,17,2,1)
        ram[ptr:ptr+15] = body
        cpu.invoke(addr['move'],word(ptr),3)
        assert bytes(ram[ptr:ptr+15]) == pack('<ii',(x+vx)%W,(y+vy)%H)+body[8:], (variant,x,y,vx,vy)
        costs.append(elapsed.value)
    print(variant,len(costs),'moves, cycles min/avg/max',min(costs),sum(costs)/len(costs),max(costs))

    # Force both signed exits, both vertical clamps and small-UFO targeting
    # across the entire field, including negative fractional pixel differences.
    ram[addr['options']+2] = 0  # sound off, manual control
    def put(name,data):
        ram[addr[name]:addr[name]+len(data)] = data
    states = []
    for x,vx in [(0,-1088),(W-1,1088),(1088,-1088),(W-1089,1088),(W//2,448)]:
        for y,vy in [(20*256,-384),(460*256,384)]:
            for sx,sy in [(0,0),(W-1,H-1),(W//2+193,H//2-1)]:
                for start,n in sections.values():
                    ram[start:start+n] = bytes(n)
                put('level',word(11))
                put('rng',pack('<H',123))
                put('ships',pack('<iihhBBBBBBB',sx,sy,0,0,1,0,0,0,0,0,100))
                put('ufo',pack('<iihhBBB',x,y,vx,vy,1,1,0))
                put('ufo_fire',word(1))
                put('ufo_turn',word(2))
                cpu.invoke(addr['play_tick'],word(0),3)
                live = 0 <= x+vx < W
                assert bytes(ram[addr['ufo']:addr['ufo']+15]) == pack(
                    '<iihhBBB',x+vx,y,vx,-vy,live,1,0)
                assert ram[addr['enemy']+12] == (99 if live else 0)
                states.append(snapshot(sections))
    return states


def profile(variant,seed,wave,expected):
    name = 'base' if variant == 'base' else 'n24'
    load,run = Path(f'physics/{name}w{wave}.txt').read_text().splitlines()
    assert load == f'LOAD /{IMAGES[variant].name}'
    args = script_args(seed,wave,'b')
    assert run.split() == ['RUN','.',*args[1:]]
    states = []
    def observe(sections):
        states.append(snapshot(sections))

    pc = ct.c_uint32.in_dll(cpu,'profile_pc')
    pc.value = load_game(variant,IMAGES[variant])[0]['play_tick']
    try:
        frames,digest,ends,_ = check(variant,args,3600,observe=observe,image=IMAGES[variant])
    finally:
        pc.value = 0
    assert (digest,ends) == (expected,0)
    assert len(states) == ct.c_uint32.in_dll(cpu,'profile_count').value == 3600
    play = ct.c_uint32.in_dll(cpu,'profile_cycles').value
    total = ct.c_uint32.in_dll(cpu,'run_cycles').value
    print(variant,wave,'play_tick',play,'timed loop',total,'trace',sha256(b''.join(states)).hexdigest(),flush=True)
    return states,frames,play,total


if __name__ == '__main__':
    assert edges('base') == edges('adl')
    for seed,wave,expected in [(123,1,'10A1CA66'),(4242,10,'1B78125C')]:
        before = profile('base',seed,wave,expected)
        after = profile('adl',seed,wave,expected)
        for i,(a,b) in enumerate(zip(before[0],after[0]),1):
            assert a == b and before[1][i] == after[1][i], (wave,i)
        assert after[2] < before[2] and after[3] < before[3]
    print('PASS: damping, wraps, UFO boundaries, targeting, 7200 full states and frame packets')
