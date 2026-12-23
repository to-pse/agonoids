#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the actual eZ80 benchmark and read back its one-page VDU report."""
import ctypes as ct
from itertools import cycle
import re
from game_trace import HIT, HOOK, called, load_game, run_game, script_args
from cpu import ram, read, word

CLOCK = ct.CFUNCTYPE(ct.c_uint32)
SWAP = b'\x17\x00\xc3'
HASH_KIND = 'ao_fnv1a32_le915_v2'
REFERENCE_HASH = {1: 'A8C05AB5', 10: '282BCEED'}
ONE_STEP_HASH = 'C6ACE418'
RESTART_HASH = '586593F4'


def check_prefetch():
    # Replay the two I08 fetches even if subsequent links move play_tick.
    # load_game clears this scratch RAM before executing the actual image.
    sp, play = 0xafcea, 0x4464f
    for ret, target in [(0x43c37, 0x445cd), (0x43c79, play)]:
        ram[ret-4:ret] = b'\xcd' + word(target)
        ram[sp:sp+3] = word(ret)
        assert called(play, sp) == (target == play)
    ram[ret-4] = 0xc4  # CALL NZ in the I10a DONE path
    assert called(play, sp)
    ram[ret-4] = 0xc3  # JP does not stack a return address
    assert not called(play, sp)


def state_bytes(addr,ticks,ends):
    # Historical images have one 16-bit state word. v2 includes x then y.
    rng_size = 4 if 'av_rng_seed' in addr else 2
    data = word(ticks)+word(ends)
    for name,size in [('rng',rng_size),('score',4),('bonus',4),('lives',3),('level',3),
                      ('wave_mass',3),('over',1),('hyper_ticks',3),('hyper_cool',3),
                      ('hyper_down',3),('ships',19),('rocks',420),('shots',60),
                      ('parts',240),('ufo',15),('enemy',90),('ufo_wait',3),
                      ('ufo_fire',3),('ufo_turn',3),('autopilot',25)]:
        start = addr[name]
        data += bytes(ram[start:start+size])
    assert len(data) == 911 + rng_size
    return data


def state_hash(addr,ticks,ends):
    h = 2166136261
    for byte in state_bytes(addr,ticks,ends):
        h = (h ^ byte)*16777619 & 0xffffffff
    return f'{h:08X}'


def check(variant, args, ticks, delays=(2,), abort=False, observe=None, image=None):
    addr,sections,cmd = load_game(variant,image)
    if 'benchmark_save' in addr:
        args = [*args,'--no-benchmark-csv']  # SD-free baseline; see benchmark_csv_test.py
    # Fail on SD access, including an otherwise invisible highscore load.
    for symbol in ('hs_load','hs_insert'):
        ram[addr[symbol]] = 0x76  # HALT
    step = 0
    packets = []
    elapsed = 0
    samples = []
    source = cycle(delays)
    calls = 0

    @CLOCK
    def clock():
        nonlocal calls, elapsed
        # A scheduler poll and a submission timestamp per frame. Exercise
        # the 32-bit wrap and account independently for catch-up and stalls.
        if calls % 2:
            dt = next(source)
            samples.append(dt)
            elapsed += dt
        calls += 1
        return (0xffffffc0 + elapsed) & 0xffffffff

    @HIT
    def tick(sp):
        nonlocal step
        if called(addr['play_tick'], sp):
            step += 1

    @HOOK
    def frame(sp, cycles):
        p,n = read(sp+3),read(sp+6)
        packets.append((step,p,bytes(ram[p:p+n]),ram[addr['over']]))
        if observe and packets[-1][2][0] == 16:
            observe(sections)

    result = run_game(addr,args,3 if abort else ticks+3,frame,tick,addr['play_tick'],clock)
    assert result & 0xffffff == 0
    assert all(p == cmd and packet.endswith(SWAP) and len(packet)<=4096
               for _,p,packet,_ in packets)
    if abort:
        assert step == len(packets) == 3 and all(pkt[0] == 16 for _,_,pkt,_ in packets)
        return
    assert step == ticks and len(packets) == len(samples)+1, (step,ticks,len(packets))
    page = packets.pop()[2]
    assert page.startswith(b'\x04\x0c\x11\x02')
    text = page[4:-3].decode('ascii')
    assert len(text.splitlines()) < 30 and max(map(len,text.splitlines())) < 80
    label = {'base':'ADL BASE','n24':'ADL NATIVE24',
             'rbase':'ADL N24 BASE','adl':'ADL N24 RENDER'}.get(variant,variant.upper())
    assert f'{label}   -Oz' in text and 'DONE' in text
    assert f'SIM TICKS {ticks}    FRAMES {len(samples)}    MOS TICKS {elapsed}\r' in text
    assert calls == 1+2*len(samples)

    frames = {}
    hist = [0]*17
    rates = []
    expected = count = duration = 0
    for (number,_,packet,_),dt in zip(packets,samples):
        expected = min(ticks,expected+min(8,dt//2))
        assert number == expected and packet[0] == 16 and b'FPS ' not in packet
        frames[number] = packet
        hist[min(16,dt)] += 1
        count += 1
        duration += dt
        if duration >= 120:
            rates.append(count*1200//duration)
            duration = count = 0
    assert list(map(int,re.findall(r': +(\d+)',text))) == hist, text
    avg = len(samples)*1200//elapsed
    assert f'FULL WINDOWS (>=120 TICKS) {len(rates)}' in text
    for key,n in [('AVG',avg),('MIN',min(rates,default=avg)),('MAX',max(rates,default=avg))]:
        assert f'{key} {n//10}.{n%10}' in text, text
    ends = int(re.search(r'GAME OVERS (\d+)',text)[1])
    if delays == (2,):
        assert ends == sum(over for _,_,_,over in packets)
    digest = re.search(r'STATE HASH ([0-9A-F]{8})',text)[1]
    assert digest == state_hash(addr,ticks,ends), (digest,state_hash(addr,ticks,ends))
    print(variant,ticks,'ticks',len(samples),'frames',ends,'game overs',digest,flush=True)
    return frames,digest,ends,text


def check_output_failure(budget):
    # A bad submission length while ACTIVE or just after COMPLETE must
    # suppress the DONE page in either case. Replace render only in RAM.
    addr,_,_ = load_game('adl')
    pc = addr['render']
    ram[pc:pc+5] = b'\x21\x00\x00\x00\xc9'  # LD HL,0; RET
    steps,output = [],[]

    @HIT
    def tick(sp):
        if called(addr['play_tick'], sp):
            steps.append(sp)

    @HOOK
    def frame(sp, cycles):
        output.append(sp)

    args = ['agonoids','--benchmark',f'--benchmark-steps={budget}','--no-benchmark-csv']
    result = run_game(addr,args,4,frame,tick,addr['play_tick'])
    assert result & 0xffffff == 1 and len(steps) == 1 and not output


if __name__ == '__main__':
    check_prefetch()
    short = check('adl',['agonoids','--benchmark=1'],1)
    assert list(short[0]) == [1] and short[1] == ONE_STEP_HASH
    assert 'SEED 123    START WAVE 1' in short[3] and 'AUTO FULL/FAST' in short[3]
    assert 'SOUND 0' in short[3] and 'SHORT RUN' in short[3]
    assert 'PROFILE w1 MODIFIED' in short[3]
    assert 'PLATFORM unknown / unknown    HOST unknown / unknown' in short[3]
    assert short == check('adl',['agonoids','--benchmark-steps=1','--benchmark=w10','--benchmark'],1)
    partial = check('adl',['agonoids','--benchmark=w10','--benchmark-steps=9',
                           '--aspect=16:9','--diag','--highscore'],9,(18,))
    assert list(partial[0]) == [8,9] and 'PROFILE w10 MODIFIED' in partial[3]
    assert 'ASPECT 16:9\r' in partial[3]
    for budget in (1,2):
        check_output_failure(budget)
    check('ref',['agonoids','--benchmark=1000000'],1000000,abort=True)
    check('adl',['agonoids','--benchmark','--benchmark-steps=1000000'],1000000,abort=True)
    args = ['agonoids','--auto=off','--sound','--seed=123','--benchmark=3600',
            '--auto-timing=slow','--lives=1','--start-wave=10','--highscore','--diag']
    manual = check('adl',args,3600)
    assert manual[2] >= 1 and 'AUTO OFF/SLOW' in manual[3] and 'SOUND 1' in manual[3]
    assert manual[1:3] == (RESTART_HASH,10) and 'PROFILE w1 MODIFIED' in manual[3]
    for seed,wave in [(123,1),(4242,10)]:
        args = script_args(seed,wave,'b')
        assert '--benchmark=3600' in args
        ref = check('ref',args,3600)
        assert ref[1:3] == (REFERENCE_HASH[wave],0)
        assert f'SEED {seed}    START WAVE {wave}' in ref[3] and 'AUTO FULL/FAST' in ref[3]
        for variant,delays in [('adl',(2,4,8,2,18,6)),('combo',(2,))]:
            run = check(variant,args,3600,delays)
            for i,packet in run[0].items():
                assert ref[0][i] == packet, (variant,seed,wave,i,len(packet),len(ref[0][i]))
            assert run[1:3] == ref[1:3], (run[1:3],ref[1:3])
            if variant == 'adl':
                named = check('adl',['agonoids',f'--benchmark=w{wave}'],3600,delays)
                assert named[:3] == run[:3]
                assert f'PROFILE w{wave} REFERENCE' in named[3]
                assert ('PROFILE w1 REFERENCE' if wave == 1 else 'PROFILE w1 MODIFIED') in run[3]
    print('PASS: benchmark ticks, restarts, ESC, packets, hashes, clock wrap, FPS and histogram')
