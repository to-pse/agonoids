/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../include/benchmark.h"
#include "../include/options.h"
#include <textformat.h>
#include "../include/version.h"

/* At most one frame per simulation tick (CLI limit 1,000,000).
 * A full interval or the entire run always spans at least two MOS ticks. */
static unsigned fps10(unsigned frames, uint32_t duration) {
    return (uint32_t)frames * (10UL * BENCH_HZ) / duration;
}

void benchmark_frame(Benchmark *b, uint32_t now) {
    uint32_t delta = now - b->last;
    b->last = now;
    ++b->histogram[delta < BENCH_OVERFLOW ? (unsigned)delta : BENCH_OVERFLOW];
    ++b->frames;
    ++b->window_frames;
    uint32_t duration = now - b->window_start;
    if (duration >= BENCH_HZ) {
        unsigned rate = fps10(b->window_frames, duration);
        if (!b->windows || rate < b->min10) b->min10 = rate;
        if (rate > b->max10) b->max10 = rate;
        ++b->windows;
        b->window_start = now;
        b->window_frames = 0;
    }
}

static void value(TextFormat *t, const char *label, uint32_t n) {
    text_add(t, label);
    text_uint(t, n, 0, ' ');
}

static void rate(TextFormat *t, const char *label, unsigned n) {
    value(t, label, n/10);
    value(t, ".", n%10);
}

/* One static text page in the existing back buffer; no printf or SD I/O. */
size_t benchmark_report(const Benchmark *b, const char *kernel, uint32_t hash,
                        uint8_t *buffer, size_t capacity) {
    static const char *const platform[] = {"unknown", "hardware", "emulator"};
    static const char *const emulator[] = {"unknown", "fab"};
    static const char *const os[] = {"unknown", "linux", "windows"};
    static const char *const arch[] = {"unknown", "aarch64", "x86_64"};
    if (capacity <= 3 || b->last == b->start) return 0;
    TextFormat t;
    text_begin(&t, (char *)buffer, capacity-3);
    uint32_t elapsed = b->last - b->start;
    unsigned avg = fps10(b->frames, elapsed);
    text_add(&t, "\x04\x0c\x11\x02\r\n    AGONOIDS " AGONOIDS_VERSION " BENCHMARK 01      ");
    text_add(&t, kernel);
    text_add(&t, "   " BENCH_OPT "   MODE 129\r\n");
    text_add(&t, "    PROFILE ");
    text_add(&t, benchmark_config.profile->name);
    text_add(&t, benchmark_config.reference ? " REFERENCE" : " MODIFIED");
    text_add(&t, "    ASPECT ");
    text_add(&t, resolved_config.aspect.value == AV_ASPECT_16_9 ? "16:9 (RENDER 4:3)" : "4:3");
    text_add(&t, "\r\n    PLATFORM ");
    text_add(&t, platform[resolved_config.platform.value]);
    text_add(&t, " / ");
    text_add(&t, emulator[resolved_config.emulator.value]);
    text_add(&t, "    HOST ");
    text_add(&t, os[resolved_config.host_os.value]);
    text_add(&t, " / ");
    text_add(&t, arch[resolved_config.host_arch.value]);
    value(&t, "\r\n    SEED ", options.seed);
    value(&t, "    START WAVE ", options.start_wave);
    value(&t, "    LIVES ", options.lives);
    text_add(&t, "   ");
    text_add(&t, auto_name(options.auto_mode));
    text_add(&t, options.auto_timing==AUTO_FAST ? "/FAST" :
                 options.auto_timing==AUTO_SLOW ? "/SLOW" : "/RELAXED");
    value(&t, "\r\n    SOUND ", options.sound);
    value(&t, "    UFO ", options.ufo);
    value(&t, "    DAMPING ", options.damping);
    value(&t, "    HYPERSPACE ", options.hyperspace);
    value(&t, "\r\n\r\n    SIM TICKS ", b->run.completed);
    value(&t, "    FRAMES ", b->frames);
    value(&t, "    MOS TICKS ", elapsed);
    value(&t, "\r\n    GAME OVERS ", b->game_overs);
    text_add(&t, "    STATE HASH ");
    for (int shift=28; shift>=0; shift-=4) {
        char digit[2] = {"0123456789ABCDEF"[(hash >> shift) & 15], 0};
        text_add(&t, digit);
    }
    rate(&t, "\r\n\r\n    FPS AVG ", avg);
    rate(&t, "     MIN ", b->windows ? b->min10 : avg);
    rate(&t, "     MAX ", b->windows ? b->max10 : avg);
    value(&t, "\r\n    120 MOS TICKS/S    FULL WINDOWS (>=120 TICKS) ", b->windows);
    if (!b->windows) text_add(&t, "   SHORT RUN");

    text_add(&t, "\r\n\r\n    FRAME TIME (MOS TICKS) : FRAMES\r\n");
    for (unsigned i=0; i<=BENCH_OVERFLOW; ++i) {
        text_add(&t, i%4 ? "    " : "\r\n\r\n    ");
        text_uint(&t, i, 2, ' ');
        text_add(&t, i==BENCH_OVERFLOW ? "+ : " : "  : ");
        text_uint(&t, b->histogram[i], 7, ' ');
    }
    text_add(&t, "\r\n\r\n    DONE   /   ESC TO EXIT");
    size_t n = t.next - (char *)buffer;
    if (t.count < 0 || (size_t)t.count != n) return 0;
    buffer[n++] = 23; buffer[n++] = 0; buffer[n++] = 0xc3;
    return n;
}
