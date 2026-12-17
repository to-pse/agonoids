#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Profile the linked games, including actual runtime calls inside render()."""
from collections import Counter
import ctypes as ct
from hashlib import sha256
from pathlib import Path
import re
from struct import pack
import subprocess
from benchmark_test import check
from cpu import cpu, ram, read, word
from game_trace import load_game, script_args
from physics_test import snapshot

PROBE = ct.CFUNCTYPE(None,ct.c_uint32,ct.c_uint32,ct.c_uint32)
watch = (ct.c_uint8 * len(ram)).in_dll(cpu,'watch')
IMAGES = {'rbase':Path('renderer/rbase.bin'), 'adl':Path('renderer/render.bin')}


def edges(variant):
    addr,_,cmd = load_game(variant,IMAGES[variant])
    packets = []

    def put(name,data):
        ram[addr[name]:addr[name]+len(data)] = data

    def render():
        length = cpu.invoke(addr['render'],b'',0) & 0xffffff
        assert 0 < length <= 4096
        packet = bytes(ram[cmd:cmd+length])
        assert packet.endswith(b'\x17\x00\xc3')
        packets.append(packet)
        return packet

    # Render one object per path, including ship and flame at the same origin.
    # Inject signed, off-screen states directly so physics cannot wrap them.
    values = sorted({q+d for q in (-640*256,-480*256,-65536,-512,-256,0,256,512,
                                   65536,480*256,640*256,-2**31,2**31-1)
                     for d in (-255,-1,0,1,255) if -2**31 <= q+d < 2**31})
    def pixel(q):
        return (abs(q)//256 * (-1 if q < 0 else 1)) & 0xffff

    for i,x in enumerate(values):
        y = values[-1-i]
        body = pack('<iihhBBB',x,y,0,0,1,0,0)
        put('rocks',body[:13]+bytes([i%3,i//3%3]))
        put('ships',body+bytes([i%64,0,1,0]))
        for name in ('shots','parts','ufo','enemy'):
            put(name,body)
        packet = render()
        xy = pack('<HH',pixel(x),pixel(y))
        for offset in (6,21,33,45,60,75,87):
            assert packet[offset:offset+4] == xy, (variant,x,y,offset,packet[offset:offset+4],xy)

    # All rows, column transitions, icon cap and EXTRA; use both HUD sizes.
    for n in range(103):
        put('lives',word(n))
        put('over',bytes([n%2]))
        render()
    # Exercise every font slot, unsupported-size fallback, spaces and unknown glyphs.
    text = b'0123456789 ABCD!?~\0'
    ram[0x82000:0x82000+len(text)] = text
    for size in (0,11,12,20,32,48,49):
        args = b''.join(word(x) for x in (0x81000,-17,479,size,3,0x82000))
        end = cpu.invoke(addr['vectorfont_append'],args,len(args)) & 0xffffff
        assert 0x81000 < end < 0x82000
        packets.append(bytes(ram[0x81000:end]))
    print(variant,len(values),'Q8 pairs, 103 lives cases, 7 font sizes')
    return packets


def division_sites(variant):
    dis = subprocess.check_output(['ez80-none-elf-objdump','-dr',
                                   f'build/{variant}-obj/main.o'],text=True)
    render = dis.split('<_render>:')[1].split('\n\n')[0]
    return {int(offset,16)-1 for offset in re.findall(r'(\w+): r_imm24\s+__ldivs\b',render)}


def profile(variant,image,args,wave):
    addr,_,_ = load_game(variant,image)
    symbols = ('render','vectorfont_append','text_uint','_ldivs','_ldivu',
               '_idivu','_idivs','_ishru','_lshru','_imulu','_ishl')
    entries = {addr[name]:name for name in symbols if name in addr}
    stack = []
    counts,cycles,sites,site_cycles = Counter(),Counter(),Counter(),Counter()
    states = []
    errors = []
    min_sp = ct.c_uint32.in_dll(cpu,'probe_min_sp')
    depth = 0

    @PROBE
    def probe(pc,sp,now):
        nonlocal depth
        if stack and pc == stack[-1][0]:
            ret,name,start,entry_sp = stack.pop()
            if sp != entry_sp+3:
                errors.append((name,sp,entry_sp))
            # Keep internal divisions of the signed helper in its inclusive
            # cost, separate from the decimal and glyph operations.
            key = stack[-1][1]+'/'+name if stack and name.startswith('_') else name
            counts[key] += 1
            cycles[key] += now-start
            if name == '_ldivs':
                sites[ret-4-addr['main']] += 1
                site_cycles[ret-4-addr['main']] += now-start
            if name == 'render':
                depth = max(depth,entry_sp-min_sp.value)
            watch[ret] = 0
        elif pc in entries and (pc == addr['render'] or stack):
            ret = read(sp)
            # Only real ADL CALLs; a runtime entry can also be reached by
            # fall-through or a jump from another helper.
            if not (4 <= ret < len(ram) and ram[ret-4] == 0xcd and read(ret-3) == pc):
                return
            if pc == addr['render']:
                min_sp.value = sp
            stack.append((ret,entries[pc],now,sp))
            watch[ret] = 1

    def observe(sections):
        states.append(snapshot(sections))

    hook = ct.c_void_p.in_dll(cpu,'game_probe')
    play = ct.c_uint32.in_dll(cpu,'profile_pc')
    for pc in entries:
        watch[pc] = 1
    hook.value = ct.cast(probe,ct.c_void_p).value
    play.value = addr['play_tick']
    try:
        frames,digest,ends,page = check(variant,args,3600,observe=observe,image=image)
    finally:
        hook.value = None
        play.value = 0
        ct.memset(watch,0,len(watch))
    assert not errors and not stack, (errors[:3],stack[:4])
    assert set(sites) == division_sites(variant)
    assert len(sites) == (14 if variant == 'rbase' else 0)
    assert len(states) == counts['render'] == ct.c_uint32.in_dll(cpu,'profile_count').value == 3600
    assert (digest,ends) == ('10A1CA66' if wave == 1 else '1B78125C',0)
    seed = 123 if wave == 1 else 4242
    assert f'SEED {seed}    START WAVE {wave}    LIVES 3    AUTO FULL/FAST' in page
    assert 'SOUND 0    UFO 1    DAMPING 1    HYPERSPACE 1' in page and 'MODE 129' in page
    cycles['play_tick'] = ct.c_uint32.in_dll(cpu,'profile_cycles').value
    cycles['loop'] = ct.c_uint32.in_dll(cpu,'run_cycles').value
    print(variant,wave,'trace',sha256(b''.join(states)).hexdigest(),
          'peak render stack below entry',depth,'VDP bytes',sum(map(len,frames.values())))
    print('cycles',dict(cycles),'calls',dict(counts))
    print('signed long division sites (offset/calls/cycles)',
          [(hex(k),v,site_cycles[k]) for k,v in sorted(sites.items())],flush=True)
    return states,frames,cycles


if __name__ == '__main__':
    assert edges('rbase') == edges('adl')
    for seed,wave in [(123,1),(4242,10)]:
        results = []
        for variant,image in IMAGES.items():
            load,run = image.with_name(f'{image.stem}{wave}.txt').read_text().splitlines()
            assert load == f'LOAD /{image.name}'
            args = script_args(seed,wave,'b')
            assert run.split() == ['RUN','.',*args[1:]]
            results.append(profile(variant,image,args,wave))
        before,after = results
        for tick,(a,b) in enumerate(zip(before[0],after[0]),1):
            assert a == b and before[1][tick] == after[1][tick], (wave,tick)
        assert before[2]['play_tick'] == after[2]['play_tick']
        for section in ('render','loop'):
            assert after[2][section] < before[2][section]
    print('PASS: signed Q8, HUD, font, 7200 full states and VDP packets')
