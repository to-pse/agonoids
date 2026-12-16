/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "lab.h"
#include "../include/textformat.h"
#include <agon/mos.h>
#include <agon/vdp.h>
#include <stdio.h>

static char rows[12][80];
static unsigned count;
static volatile unsigned sink;

static void display(const char *state) {
    vdp_cls();
    puts("AGONOIDS  HIT LAB  01  " OPT "   MODE 129   MOS ticks / batches of 128");
    for (unsigned i=0; i<count; ++i) puts(rows[i]);
    puts(state);
    vdp_swap();
    /* No synchronous pixel query: the CLI emulator has no pixel responder.
     * The first timed run in each cell is a discarded calibration pass. */
}

static int proceed(void) {
    while (vdp_getKeyCode()) {}
    unsigned key;
    do { key = vdp_getKeyCode(); } while (key != 27 && key != 32);
    while (vdp_getKeyCode()) {}
    return key == 32;
}

/* Calibrate each cell separately. No I/O inside intervals. Discard pilots,
 * retain ONE contiguous interval of >= 240 MOS ticks, never sum short spans. */
static int measure(Batch *run, TextFormat *line) {
    unsigned reps = 16;
    int pilot = 1;
    for (;;) {
        if (vdp_getKeyCode() == 27) return 0;
        uint32_t start = getsysvar_time();
        unsigned value = run(reps);
        uint32_t elapsed = getsysvar_time() - start;
        sink = value;
        if (!pilot && elapsed >= 240) {
            text_uint(line,elapsed,4,' ');
            text_add(line,"/");
            text_uint(line,reps,5,'0');
            return 1;
        }
        pilot = 0;
        if (reps == 65535) return 0;
        uint32_t next = (uint32_t)reps*270/(elapsed ? elapsed : 1);
        if (elapsed < 240 && next <= reps) next = reps+1;
        if (next < 1) next = 1;
        if (next > 65535) next = 65535;
        reps = (unsigned)next;
    }
}

static int row(const char *label, const Method *methods) {
    TextFormat line;
    text_begin(&line,rows[count],sizeof rows[0]);
    text_add(&line,label);
    for (unsigned i=0; i<7; ++i)
        if (!measure(methods[i].run,&line)) return 0;
    ++count;
    display("Measuring next row ... hold ESC to abort.");
    return 1;
}

static void run_lab(void) {
    TextFormat t;
    display("Checking all kernels ...");
    int ok = verify();
    text_begin(&t,rows[count++],sizeof rows[0]);
    text_add(&t,ok ? "PASS hits=" : "FAIL index=");
    text_uint(&t,checked,0,' ');
    text_add(&t,ok ? "  Q8=3x128  incl. ADL" : "  kernel=");
    if (!ok) text_add(&t,failure);
    display(ok ? "SPACE: benchmark (several minutes)   ESC: exit" : "Stop. Photo please. SPACE/ESC: exit");
    if (!proceed() || !ok) return;

    text_begin(&t,rows[count++],sizeof rows[0]);
    text_add(&t,"hit       empty       ref       bias      early     native     combo       adl");
    display("Measuring field ... hold ESC to abort.");
    for (dataset=0; dataset_name(dataset); ++dataset)
        if (!row(dataset_name(dataset),collision_methods)) return;
    text_begin(&t,rows[count++],sizeof rows[0]);
    text_add(&t,"bits      empty      sdiv      udiv       raw     ushift      bias       mag");
    if (!row("16   ",division_methods) || !row("24   ",division_methods+7) ||
        !row("32   ",division_methods+14)) return;
    display("DONE. Photo please. SPACE / ESC: exit");
    proceed();
}

int main(void) {
    vdp_mode(129);
    vdp_cursor_enable(false);
    run_lab();
    vdp_mode(0);
    vdp_cursor_enable(true);
    return 0;
}
