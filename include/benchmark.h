/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef AGONOIDS_BENCHMARK_H
#define AGONOIDS_BENCHMARK_H
#include <stdint.h>
#include <stddef.h>
#include <agonvec/benchmark_run.h>

enum { BENCH_OVERFLOW = 16, BENCH_HZ = 120 };
typedef struct {
    uint32_t start, last, window_start;
    av_benchmark_run run;
    unsigned frames, game_overs;
    unsigned histogram[BENCH_OVERFLOW+1];
    unsigned window_frames, windows, min10, max10;
} Benchmark;

void benchmark_frame(Benchmark *b, uint32_t now);
size_t benchmark_report(const Benchmark *b, const char *kernel, uint32_t hash,
                        uint8_t *buffer, size_t capacity);
#endif
