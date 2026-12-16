#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Verify linked MOS kernels with CEmu, using a flat, one-cycle-per-byte bus."""
import csv
import ctypes as ct
from pathlib import Path
import re
import struct
from vectors import NAMES, scalars, workload

cpu = ct.CDLL('./build/cpu.so')
cpu.invoke.argtypes = [ct.c_uint32, ct.c_char_p, ct.c_uint]
cpu.invoke.restype = ct.c_uint32
elapsed = ct.c_uint32.in_dll(cpu, 'elapsed')
ram = (ct.c_ubyte * (1 << 20)).in_dll(cpu, 'ram')


def word(x):
    return (x & 0xffffff).to_bytes(3, 'little')


def read(addr, n=3):
    return int.from_bytes(ram[addr:addr+n], 'little')


def run(level, out):
    data = Path(f'bin/hit-{level}.bin').read_bytes()
    assert data[64:69] == b'MOS\x00\x01'
    ct.memset(ram, 0, len(ram))
    ram[0x40000:0x40000+len(data)] = data
    table = Path(f'build/hit-{level}.map').read_text()
    addr = {s:int(n,16) for n,s in re.findall(r'^\s*(0x\w+)\s+_(\w+)$',table,re.M)}

    def call(fn, args=b'', bits=24):
        entry = addr[fn] if isinstance(fn,str) else fn
        value = cpu.invoke(entry,args,len(args))
        return value & ((1 << bits)-1)

    def batch(group, index, expect):
        # Execute the actual timed loop, including data loads and call overhead.
        pc = read(addr[group+'_methods']+index*6+3)
        assert call(pc,word(2)) == 2*expect & 0xffffff, (group,index,expect)
        return elapsed.value

    def record(kernel, case, costs, batch_cost=''):
        out.writerow([level,kernel,case,len(costs),min(costs),
                      f'{sum(costs)/len(costs):.2f}',max(costs),batch_cost])

    passed = call('verify')
    count = read(addr['checked'],4)
    if passed != 1 or count != 25058:
        p = read(addr['failure'])
        raise RuntimeError((level,count,bytes(ram[p:p+16]).split(b'\0')[0]))
    print(level, 'target verify PASS:', count, 'pairs + 3 x 128 Q8 vectors')

    for i,name in enumerate(NAMES):
        ram[addr['dataset']:addr['dataset']+3] = word(i)
        for j,kernel in enumerate(('empty','ref','bias','early','native','combo','adl')):
            costs = []
            total = 0
            for a,b,r,kind in workload(name):
                ram[0x80000:0x80008] = struct.pack('<ii',*a)
                ram[0x80100:0x80108] = struct.pack('<ii',*b)
                args = word(0x80000)+word(0x80100)+word(r)
                value = call('hit_'+kernel,args)
                assert value == (kind == 3 and j != 0), (level,kernel,a,b,r,value,kind)
                costs.append(elapsed.value)
                total += value
            record('hit_'+kernel,name,costs,batch('collision',j,total))

    methods = ('s_empty','s_div','u_div','s_raw','u_shift','s_bias','s_mag',
               's_d2','u_d2','s_d16','u_d16','s_d1024','u_d1024')
    for i,w in enumerate((16,24,32)):
        for j,method in enumerate(methods):
            ty,op = method.split('_')
            fn = f'{ty}{w}_{op}'
            costs = []
            total = 0
            for x in scalars(w):
                u = x % (1 << w)
                d = int(op[1:]) if op in ('d2','d16','d1024') else 256
                expected = u//d if ty == 'u' else abs(x)//d * (-1 if x < 0 else 1)
                if op == 'raw':
                    expected = x//256
                if op == 'empty':
                    expected = x
                value = call(fn,u.to_bytes(6,'little'),w)
                assert value == expected % (1 << w), (level,fn,x,value,expected)
                costs.append(elapsed.value)
                total += expected
            record(fn,'scalar',costs,batch('division',i*7+j,total) if j < 7 else '')
    print(level, 'direct kernels and 63 batch checksums PASS')
    costs = []
    for x in scalars(32):
        expected = abs(x)//256 * (-1 if x < 0 else 1)
        assert call('s32_adl',struct.pack('<i',x),32) == expected & 0xffffffff
        costs.append(elapsed.value)
    record('s32_adl','scalar',costs)
    for high in (-8388608,-65536,-256,-2,-1,0,1,255,65535,8388607):
        for low in range(256):
            x = high*256 + low
            expected = abs(x)//256 * (-1 if x < 0 else 1)
            assert call('s32_adl',struct.pack('<i',x),32) == expected & 0xffffffff
    print(level, 'ADL div256 edge tests PASS')

    # Test the actual driver logic separately. Fake only I/O in a RAM copy.
    hooks = {'clock_pc':'getsysvar_time','key_pc':'vdp_getKeyCode','puts_pc':'puts'}
    for symbol in (*hooks.values(),'vdp_mode','vdp_cursor_enable','vdp_clear_screen','vdp_swap'):
        ram[addr[symbol]] = 0xc9  # RET
    for hook,symbol in hooks.items():
        ct.c_uint32.in_dll(cpu,hook).value = addr[symbol]
    assert call('main') == 0
    ct.c_uint32.in_dll(cpu,'clock_pc').value = 0
    screen = [row.value.decode() for row in ((ct.c_char*80)*14).in_dll(cpu,'screen')]
    assert level in screen[0] and 'PASS hits=25058' in screen[1] and 'DONE.' in screen[-1]
    for name,row in zip((*NAMES,'16','24','32'),screen[3:9]+screen[10:13]):
        assert row[:5].strip() == name and len(row) == 75, row
        for offset in range(5,75,10):
            ticks,reps = map(int,row[offset:offset+10].split('/'))
            assert ticks >= 240 and 1 <= reps <= 65535, row
    print(level, 'main with synthetic I/O: 63 cells and DONE PASS')


if __name__ == '__main__':
    with open('build/cpu.csv','w',newline='') as f:
        out = csv.writer(f,lineterminator='\n')
        out.writerow(['level','kernel','case','calls','min','mean','max','batch_256'])
        for level in ('Oz','Os','O2','O3'):
            run(level,out)
