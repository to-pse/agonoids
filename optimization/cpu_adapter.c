/* SPDX-License-Identifier: GPL-3.0-or-later
 * Optional, host only. Link to CEmu's CPU core, no calculator OS or ROM.
 * Execute a single ADL function with caller-supplied stack arguments.
 */
#include "cpu.h"
#include "asic.h"
#include "control.h"
#include "interrupt.h"
#include "mem.h"
#include "port.h"
#include <stdlib.h>
#include <string.h>

asic_state_t asic;
control_state_t control;
interrupt_state_t intrpt[2];
uint8_t ram[1 << 20];
uint32_t elapsed;

/* Optional driver test only: intercept linked I/O functions, use a synthetic
 * clock and feed a space at each prompt. No changes to the on-disk binary. */
uint32_t clock_pc, key_pc, puts_pc;
char screen[14][80];
static unsigned line, key;
/* Game A/B mode: one fixed simulation step per frame. */
void (*game_frame)(uint32_t sp, uint32_t cycles);
void (*game_hit)(uint32_t sp);
uint32_t (*game_clock)(void);
uint32_t frame_limit, hit_pc;
static unsigned frames;
/* Optional linked-game profiling: observe instruction fetches, never patch
 * the code or charge simulated cycles for the measurement itself. */
uint32_t profile_pc, profile_cycles, profile_count, run_cycles;
static uint32_t profile_return, profile_start, clock_start;
/* Host-only fetch probes. The observer can arm the actual return PC at
 * function entry to measure nested calls without changing target memory. */
uint8_t watch[sizeof ram];
uint32_t probe_min_sp;
void (*game_probe)(uint32_t pc, uint32_t sp, uint32_t cycles);

static void simulate_io(uint32_t address) {
    if (game_frame) {
        if (game_probe) {
            if (cpu.registers.SPL < probe_min_sp) probe_min_sp = cpu.registers.SPL;
            if (watch[address]) game_probe(address, cpu.registers.SPL, cpu.cycles);
        }
        if (profile_pc) {
            if (address == profile_pc) {
                unsigned sp = cpu.registers.SPL;
                profile_return = ram[sp] | ram[sp+1]<<8 | ram[sp+2]<<16;
                profile_start = cpu.cycles;
            } else if (profile_return && address == profile_return) {
                profile_cycles += cpu.cycles - profile_start;
                ++profile_count;
                profile_return = 0;
            }
        }
        if (address == key_pc) {
            cpu.registers.A = frames == frame_limit ? 27 : 0;
            ++frames;
        } else if (address == clock_pc) {
            if (!clock_start) clock_start = cpu.cycles;
            run_cycles = cpu.cycles - clock_start;
            uint32_t ticks = game_clock ? game_clock() : 2*frames;
            cpu.registers.HL = ticks & 0xffffff;
            cpu.registers.E = ticks >> 24;
        } else if (address == puts_pc) {
            game_frame(cpu.registers.SPL, cpu.cycles);
        } else if (address == hit_pc) {
            game_hit(cpu.registers.SPL);
        }
        return;
    }
    if (address == clock_pc) {
        uint32_t ticks = cpu.cycles / 8192;
        cpu.registers.HL = ticks & 0xffffff;
        cpu.registers.E = ticks >> 24;
    } else if (address == key_pc) {
        cpu.registers.A = key && !--key ? 32 : 0;
    } else if (address == puts_pc) {
        unsigned sp = cpu.registers.SPL + 3;
        unsigned ptr = ram[sp] | ram[sp+1]<<8 | ram[sp+2]<<16;
        if (ptr > sizeof ram-80) abort();
        const char *s = (const char *)ram+ptr;
        if (!strncmp(s,"AGONOIDS",8)) line = 0;
        if (!strncmp(s,"SPACE:",6) || !strncmp(s,"DONE.",5)) key = 2;
        if (line >= 14 || strnlen(s,80) >= 80) abort();
        strcpy(screen[line++],s);
    }
}

enum { SP = 0xaff00, STOP = 0x3f000 };

uint8_t mem_read_cpu(uint32_t address, bool fetch) {
    if (address >= sizeof ram) abort();
    ++cpu.cycles;
    if (fetch && clock_pc) simulate_io(address);
    if (fetch && address == STOP) {
        cpu_set_signal(CPU_SIGNAL_ANY_KEY); /* clearable stop signal */
        cpu.next = 0; /* end the core's current execution slice at RET */
    }
    return ram[address];
}
void mem_write_cpu(uint32_t address, uint8_t value) {
    if (address >= sizeof ram) abort();
    ++cpu.cycles;
    ram[address] = value;
}
uint32_t sched_event_next_cycle(void) { return game_frame ? 2000000000 : 1000000000; }
bool unprivileged_code(void) { return false; }
uint8_t bus_rand(void) { abort(); }
uint8_t port_read_byte(uint16_t port) { (void)port; abort(); }
void port_write_byte(uint16_t port, uint8_t x) { (void)port; (void)x; abort(); }
void gui_console_printf(const char *fmt, ...) { (void)fmt; abort(); }
void gui_console_err_printf(const char *fmt, ...) { (void)fmt; abort(); }

uint32_t invoke(uint32_t entry, const void *args, unsigned size) {
    frames = 0;
    profile_return = profile_cycles = profile_count = clock_start = run_cycles = 0;
    memset(&cpu,0,sizeof cpu);
    cpu_clear_signals();
    cpu.registers.SPL = SP;
    cpu.registers.IX = 0x123456;
    ram[SP] = STOP & 255;
    ram[SP+1] = (STOP >> 8) & 255;
    ram[SP+2] = STOP >> 16;
    if (size > 64) abort();
    memcpy(ram+SP+3,args,size);
    cpu_flush(entry,true);
    cpu.cycles = 0;
    cpu_execute();
    if (cpu.registers.PC != STOP || cpu.registers.SPL != SP+3 ||
        cpu.registers.IX != 0x123456 || cpu_check_signals() != CPU_SIGNAL_ANY_KEY) {
        fprintf(stderr,"ADL failure: entry=%x pc=%x sp=%x ix=%x cycles=%u\n",
                entry,cpu.registers.PC,cpu.registers.SPL,cpu.registers.IX,cpu.cycles);
        abort();
    }
    elapsed = cpu.cycles;
    return cpu.registers.HL | ((uint32_t)cpu.registers.E << 24);
}
