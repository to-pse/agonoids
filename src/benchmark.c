/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../include/benchmark.h"
#include "../include/options.h"
#include <textformat.h>
#include <stdio.h>
#include <report_build.h>
#include "../include/version.h"

#define STRINGIFY_(x) #x
#define STRINGIFY(x) STRINGIFY_(x)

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
    text_add(&t, "   " STRINGIFY(BENCH_OPT) "   MODE 129\r\n");
    text_add(&t, "    PROFILE ");
    text_add(&t, benchmark_config.profile->name);
    text_add(&t, benchmark_config.reference ? " REFERENCE" : " MODIFIED");
    text_add(&t, "    ASPECT ");
    text_add(&t, resolved_config.aspect.value == AV_ASPECT_16_9 ? "16:9" : "4:3");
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

static const char header[] = AV_BCSV_HEADER ","
    "ao_selection,ao_kernel,ao_mode,ao_start_wave_req,ao_start_wave,ao_lives_req,ao_lives,"
    "ao_auto_timing_req,ao_auto_timing,ao_ufo_req,ao_ufo,ao_damping_req,ao_damping,"
    "ao_hyperspace_req,ao_hyperspace,ao_step_ticks,ao_catchup_max,ao_game_overs,ao_controller,"
    "ao_short_run,ao_dt0,ao_dt1,ao_dt2,ao_dt3,ao_dt4,ao_dt5,ao_dt6,ao_dt7,ao_dt8,ao_dt9,"
    "ao_dt10,ao_dt11,ao_dt12,ao_dt13,ao_dt14,ao_dt15,ao_dt16plus\n";
_Static_assert(AV_BCSV_CORE_FIELDS + 37 == 126 && sizeof header == 1408, "AGONOIDS schema 2");

typedef struct {
    const Benchmark *b;
    const char *kernel;
} Export;

static const char *const modes[] = {"OFF", "EVADE", "FIRE", "FULL"};
static const char *const timings[] = {"FAST", "RELAXED", "SLOW"};
static const char *const reasons[] = {NULL, "USER", "SETUP", "PACKET", "RESULT_TEXT"};

static av_bcsv_status verdict(BenchStatus status) {
    return status == BENCH_OK ? AV_BCSV_OK :
           status == BENCH_USER ? AV_BCSV_ABORTED : AV_BCSV_ERR;
}

static av_bcsv_switch toggle(bool on) {
    return on ? AV_BCSV_ON : AV_BCSV_OFF;
}

static bool sample(const void *ctx, uint8_t index, av_bcsv_row *r) {
    (void)index;
    const Benchmark *b = ((const Export *)ctx)->b;
    BenchStatus measured = b->status == BENCH_RESULT_TEXT ? BENCH_OK : b->status;
    r->status = verdict(measured);
    r->reason = reasons[measured];
    r->seed = options.seed;
    r->seed_mode = "FIXED";
    r->step_budget = (av_bcsv_number){benchmark_config.steps, true};
    r->aspect_render = resolved_config.aspect.value;
    r->sound = toggle(options.sound);
    r->diag = toggle(options.diagnostics);
    r->highscore = toggle(options.highscore);
    r->autopilot = modes[options.auto_mode];
    r->renderer = "AO_VECTOR";
    r->ack = "NONE";
    if (b->run.status == AV_BENCHMARK_IDLE) return true;

    uint32_t elapsed = b->last - b->start;
    r->steps = (av_bcsv_number){b->run.completed, true};
    r->frames = (av_bcsv_count){{b->frames, 0}, true};
    r->frame_basis = "submitted";
    r->ticks = (av_bcsv_count){{elapsed, 0}, true};
    r->fps_round = AV_CSV_FLOOR;
    r->fps_decimals = 1;
    if (b->windows) {
        r->fps_min = (av_bcsv_number){b->min10, true};
        r->fps_max = (av_bcsv_number){b->max10, true};
    } else if (elapsed) {
        r->fps_min = r->fps_max = (av_bcsv_number){fps10(b->frames, elapsed), true};
    }
    r->window_rule = "elapsed_ge";
    r->window_ticks = BENCH_HZ;
    r->window_count = b->windows;
    if (measured == BENCH_OK) {
        r->end_hash_kind = "ao_fnv1a32_le913_v1";
        r->end_hash = (av_bcsv_number){b->hash, true};
    }
    return true;
}

static bool switch_pair(av_csv_writer *w, bool present, bool requested, bool actual) {
    return (present ? av_csv_token(w, requested ? "ON" : "OFF", 3) : av_csv_empty(w)) &&
           av_csv_token(w, actual ? "ON" : "OFF", 3);
}

static bool extra(av_csv_writer *w, const void *ctx, uint8_t index) {
    (void)index;
    const Export *e = ctx;
    const Benchmark *b = e->b;
    const BenchmarkRequest *q = &benchmark_request;
    if (!av_csv_token(w, q->selection, 7) || !av_csv_token(w, e->kernel, 5) ||
        !av_csv_uint(w, 129) ||
        !(q->wave_set ? av_csv_uint(w, q->game.start_wave) : av_csv_empty(w)) ||
        !av_csv_uint(w, options.start_wave) ||
        !(q->lives_set ? av_csv_uint(w, q->game.lives) : av_csv_empty(w)) ||
        !av_csv_uint(w, options.lives) ||
        !(q->timing_set ? av_csv_token(w, timings[q->game.auto_timing], 7) : av_csv_empty(w)) ||
        !av_csv_token(w, timings[options.auto_timing], 7) ||
        !switch_pair(w, q->ufo_set, q->game.ufo, options.ufo) ||
        !switch_pair(w, q->damping_set, q->game.damping, options.damping) ||
        !switch_pair(w, q->hyperspace_set, q->game.hyperspace, options.hyperspace) ||
        !av_csv_uint(w, 2) || !av_csv_uint(w, 8)) return false;
    if (b->run.status == AV_BENCHMARK_IDLE) {
        for (unsigned i=0; i<20; ++i) if (!av_csv_empty(w)) return false;
        return true;
    }
    const char *controller = b->run.status == AV_BENCHMARK_COMPLETE ? "COMPLETE" :
                             b->run.status == AV_BENCHMARK_ABORTED ? "ABORTED" : "FAILED";
    if (!av_csv_uint(w, b->game_overs) || !av_csv_token(w, controller, 8) ||
        !av_csv_uint(w, !b->windows)) return false;
    for (unsigned i=0; i<=BENCH_OVERFLOW; ++i)
        if (!av_csv_uint(w, b->histogram[i])) return false;
    return true;
}

void benchmark_save(const Benchmark *b, const av_report_env *env, const char *kernel,
                    BenchmarkFile *file, uint8_t *buffer, size_t capacity) {
    const BenchmarkRequest *q = &benchmark_request;
    const av_bcsv_run run = {
        .profile = benchmark_config.profile->name,
        .reference = benchmark_config.reference ? "REFERENCE" : "MODIFIED",
        .status = verdict(b->status), .reason = reasons[b->status],
        .seed_req = q->game.seed, .steps_req = {q->steps, q->steps != 0},
        .aspect_req = q->aspect,
        .sound_req = q->sound_set ? toggle(q->game.sound) : AV_BCSV_UNKNOWN,
        .diag_req = q->diagnostics_set ? toggle(q->game.diagnostics) : AV_BCSV_UNKNOWN,
        .highscore_req = q->highscore_set ? toggle(q->game.highscore) : AV_BCSV_UNKNOWN,
        .auto_req = q->mode_set ? modes[q->game.auto_mode] : NULL
    };
    const Export ctx = {b, kernel};
    const av_report_meta meta = {&report_build, &resolved_config, env, NULL};
    const av_bcsv_job job = {
        q->directory, "AGONOIDS", BENCHMARK_STEM, header, &meta, &run, sample, 37, 1, extra, &ctx
    };
    av_csv_result result;
    file->status = av_benchmark_csv_save(&job, file->path, sizeof file->path,
                                         (char *)buffer, capacity, &result);
    if (!result.file_number) file->path[0] = 0;
}

/* Back in MOS text mode. A storage error never changes the measured result. */
int benchmark_exit(BenchStatus status, const BenchmarkFile *file) {
    static const char *const names[] = {
        "OK", "DISABLED", "ERR ARG", "ERR TOKEN", "ERR FIELDS", "ERR SPACE",
        "ERR RANGE", "ERR EMIT", "ERR STAT", "ERR NUMBER_LIMIT", "ERR COLLISION",
        "ERR CREATE", "ERR WRITE", "ERR SHORT_WRITE", "ERR CLOSE", "ERR VERIFY"
    };
    bool failed = status != BENCH_OK && status != BENCH_USER;
    if (file->status == AV_CSV_DISABLED) return failed;
    fputs(failed ? "Benchmark ERR " : status == BENCH_USER ? "Benchmark ABORTED " :
          "Benchmark OK", stdout);
    puts(reasons[status] ? reasons[status] : "");
    fputs("CSV ", stdout);
    fputs(names[file->status], stdout);
    if (*file->path) fputs(" ", stdout);
    puts(file->path);
    return failed || file->status != AV_CSV_OK;
}
