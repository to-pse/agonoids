#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare linked game binaries tick by tick, substituting only external I/O."""
import ctypes as ct
import hashlib
from pathlib import Path
import re
import subprocess
from cpu import cpu, ram, read, word

FRAMES = 1200
KEYMAP = 0xbc405  # MOS 3.0.2 bitmap, initially clear in the CPU model
SYSVARS = 0xbc000  # synthetic MOS page, including a quiet GP echo byte
HOOK = ct.CFUNCTYPE(None, ct.c_uint32, ct.c_uint32)
HIT = ct.CFUNCTYPE(None, ct.c_uint32)
VDP_ENTER = b'\x16\x81\x17\0\xc0\0\x17\x01\0'
VDP_FENCE = b'\x17\0\xca\x17\0\x84\0\0\0\0'
VDP_LEAVE = b'\x16\0\x17\x01\x01'
VDP_GP = b'\x17\0\x80'
VDP_AUDIO = b'\x17\0\x85'


def called(pc, sp):
    # CEmu may prefetch the next symbol after RET. Check both the ADL
    # CALL opcode and its 24-bit target at the stacked return address.
    ret = read(sp)
    if not 4 <= ret < len(ram) or read(ret-3) != pc:
        return False
    op = ram[ret-4]
    return op == 0xcd or (op & 0xc7) == 0xc4  # CALL or CALL cc (I10a DONE: CALL NZ)


def mos_write(addr, sp):
    if called(addr['mos_puts'], sp):
        return True
    # Tail jumps retain the original return PC, including the chain
    # upload -> vdp_adv_write_block_data -> mos_puts for shape data.
    return any(name in addr and called(addr[name], sp) for name in (
        'vdp_define_colour', 'vdp_adv_write_block_data', 'upload',
        'vdp_audio_volume_envelope_ADSR', 'vdp_audio_play_note'))


def load_game(variant, image=None, graphics=False):
    base = Path('build') / variant
    if image is None and variant != 'combo':
        image = Path(f'build/game/ago-{variant}.bin')
    obj = subprocess.check_output(['ez80-none-elf-nm',f'build/{variant}-obj/main.o'],text=True)
    return load_image(base, obj, graphics, variant in ('adl','base','n24','rbase'), image)


def load_image(base, obj, graphics=True, adl=True, image=None):
    """Load a linked image with main.o's local nm symbols (also archived builds)."""
    data = (base/'agonoids.bin').read_bytes()
    if image is not None:
        assert data == image.read_bytes()
    table = (base/'agonoids.map').read_text()
    addr = {s:int(n,16) for n,s in re.findall(r'^\s*(0x\w+)\s+_(\w+)$',table,re.M)}
    assert ('hit_adl' in addr) == adl
    sections = {s:(int(n,16),int(size,16)) for s,n,size in re.findall(
        r'^ \.(data|bss)\s+(0x\w+)\s+(0x\w+)\s+\S+/main\.o$',table,re.M)}
    offsets = {s:int(n,16) for n,s in re.findall(r'^(\w+) b _(\w+)$',obj,re.M)}
    cmd = sections['bss'][0] + offsets['cmd']
    for offset,name in re.findall(r'^(\w+) t _(\w+)$',obj,re.M):
        addr[name] = addr['main'] + int(offset,16)
    for section,code in [('bss','b'),('data','d')]:
        for offset,name in re.findall(r'^(\w+) '+code+r' _(\w+)$',obj,re.M):
            addr[name] = sections[section][0] + int(offset,16)
    ct.memset(ram,0,len(ram))
    ram[0x40000:0x40000+len(data)] = data

    # Stub VDP and SD operations in RAM only; no keyboard/joystick activity.
    for name,pc in addr.items():
        if (name.startswith('vdp_') and not graphics) or name in ('mos_puts','getsysvar_time','resetJoysticks','vdp_getKeyCode'):
            ram[pc] = 0xc9
    if 'sys_vars' in addr:
        pc = addr['sys_vars']  # run_game starts at main, after startup
        ram[pc:pc+3] = word(SYSVARS)
    if 'av_scorestore_load' in addr:
        pc = addr['ffs_fopen']
        ram[pc:pc+3] = b'\x3e\x04\xc9'  # FR_NO_FILE; keep table initialization and load
    else:
        ram[addr['hs_load']] = 0xc9  # older comparison images
    # No MOS function table in the CPU model. Keep the actual resolver and reader.
    if 'av_mos_lookup_readvar' in addr:
        pc = addr['av_mos_lookup_readvar']
        ram[pc:pc+3] = b'\x3e\x17\xc9'       # LD A,23 (MOS_UNSUPPORTED); RET
    pc = addr['getJoystickButtons']
    ram[pc:pc+5] = b'\x21\xff\xff\xff\xc9'  # LD HL,-1; RET
    if 'mos_getkbmap' in addr:
        pc = addr['mos_getkbmap']
        ram[pc:pc+5] = b'\x21' + word(KEYMAP) + b'\xc9'  # LD HL,map; RET
    if 'vdp_getKeyMap' in addr:             # older comparison images
        pc = addr['vdp_getKeyMap']
        ram[pc:pc+2] = b'\xaf\xc9'          # XOR A; RET
    for key,name in [('clock_pc','getsysvar_time'),('key_pc','vdp_getKeyCode'),('puts_pc','mos_puts')]:
        ct.c_uint32.in_dll(cpu,key).value = addr[name]
    return addr,sections,cmd


def script_args(seed, wave, prefix=''):
    scripts = []
    for kind in ('ref','adl'):
        load,run = Path(f'game/{prefix}{kind}{wave}.txt').read_text().splitlines()
        assert load == f'LOAD /ago-{kind}.bin' and run.startswith('RUN . ')
        scripts.append(run.split()[2:])
    assert scripts[0] == scripts[1]
    args = ['agonoids',*scripts[0]]
    assert f'--seed={seed}' in args and f'--start-wave={wave}' in args
    return args


def run_game(addr, args, limit, frame, hook, hook_pc, clock=None, raw_vdp=False, wire=None):
    ct.c_uint32.in_dll(cpu,'frame_limit').value = limit
    ptr = 0x80100
    for i,arg in enumerate(args):
        buf = arg.encode()+b'\0'
        ram[0x80000+3*i:0x80003+3*i] = word(ptr)
        ram[ptr:ptr+len(buf)] = buf
        ptr += len(buf)

    ct.c_uint32.in_dll(cpu,'hit_pc').value = hook_pc
    @HOOK
    def output(sp, cycles):
        if not mos_write(addr, sp):
            return
        if wire:
            p, n = read(sp+3), read(sp+6)
            wire(bytes(ram[p:p+n]))
        if not raw_vdp and 'av_vdp_pixel' in addr:
            p, n = read(sp+3), read(sp+6)
            if p != addr['cmd']:
                if n == len(VDP_FENCE) and bytes(ram[p:p+n]) == VDP_FENCE:
                    ram[SYSVARS+4] |= 4  # synchronous point reply in the CPU model
                elif n == 4 and bytes(ram[p:p+3]) == VDP_GP:
                    ram[SYSVARS+0x37] = ram[p+3]
                elif n >= 5 and bytes(ram[p:p+3]) == VDP_AUDIO:
                    ram[SYSVARS+13:SYSVARS+15] = bytes([ram[p+3], 1])
                    ram[SYSVARS+4] |= 8
                return
        frame(sp, cycles)

    callbacks = {'game_frame':output, 'game_hit':hook, 'game_clock':clock}
    for key,callback in callbacks.items():
        ct.c_void_p.in_dll(cpu,key).value = ct.cast(callback,ct.c_void_p).value
    try:
        return cpu.invoke(addr['main'],word(len(args))+word(0x80000),6)
    finally:
        for key in callbacks:
            ct.c_void_p.in_dll(cpu,key).value = None


def trace(variant, seed, wave):
    addr,sections,cmd = load_game(variant)
    args = script_args(seed,wave)
    ticks = []
    invalid = []
    calls = 0

    @HIT
    def hit(sp):
        nonlocal calls
        calls += 1
        r = read(sp+9)
        for ptr in (read(sp+3),read(sp+6)):
            if ptr+15 > len(ram) or read(ptr,4) >= 640*256 or read(ptr+4,4) >= 480*256 or r > 50:
                invalid.append((len(ticks)+1,ptr,r))

    @HOOK
    def frame(sp, cycles):
        # All of main.o's mutable state, including RNG, bodies, autopilot,
        # score, diagnostic text and the entire rendering command buffer.
        state = hashlib.sha256()
        for section in ('data','bss'):
            start,size = sections[section]
            state.update(ct.string_at(ct.addressof(ram)+start,size))
        ticks.append((state.digest(),read(sp+3),read(sp+6),cycles))

    result = run_game(addr,args,FRAMES,frame,hit,addr.get('hit_adl',0xffffffff))
    if variant == 'adl':
        assert calls > 0 and not invalid, (calls,invalid[:5])
    assert result & 0xffffff == 0 and len(ticks) == FRAMES, (variant,result,len(ticks))
    assert all(p == cmd and 0 < n <= 4096 for _,p,n,_ in ticks)
    assert len({digest for digest,_,_,_ in ticks}) > FRAMES//2
    assert b'AUTO FULL/FAST' in bytes(ram[cmd:cmd+4096])
    return [(digest,n) for digest,_,n,_ in ticks], ticks[-1][3]-ticks[0][3], calls


if __name__ == '__main__':
    for seed,wave in [(123,1),(4242,10)]:
        for variant in ('ref','adl','combo'):
            frames,cycles,calls = trace(variant,seed,wave)
            if variant == 'ref':
                expected = frames
            for i,(before,after) in enumerate(zip(expected,frames),1):
                if before != after:
                    raise RuntimeError(f'{variant} seed={seed} wave={wave} mismatch at tick {i}')
            digest = hashlib.sha256(b''.join(d+word(n) for d,n in frames)).hexdigest()
            print(variant,seed,wave,len(frames),digest,cycles,calls or '-',flush=True)
