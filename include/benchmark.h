/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef AGONOIDS_BENCHMARK_H
#define AGONOIDS_BENCHMARK_H
#include <stdint.h>
#include <stddef.h>
#include <agonvec/benchmark_run.h>
#include <agonvec/benchmark_csv.h>

enum { BENCH_OVERFLOW = 16, BENCH_HZ = 120 };
typedef enum { BENCH_OK, BENCH_USER, BENCH_SETUP, BENCH_PACKET, BENCH_RESULT_TEXT } BenchStatus;
typedef struct {
    uint32_t start, last, window_start;
    av_benchmark_run run;
    unsigned frames, game_overs;
    unsigned histogram[BENCH_OVERFLOW+1];
    unsigned window_frames, windows, min10, max10;
    uint32_t hash;
    BenchStatus status;
} Benchmark;

typedef struct {
    char path[AV_CSV_PATH_MAX+1];
    av_csv_status status;
} BenchmarkFile;

void benchmark_frame(Benchmark *b, uint32_t now);
size_t benchmark_report(const Benchmark *b, const char *kernel, uint32_t hash,
                        uint8_t *buffer, size_t capacity);
void benchmark_save(const Benchmark *b, const av_report_env *env, const char *kernel,
                    BenchmarkFile *file, uint8_t *buffer, size_t capacity);
int benchmark_exit(BenchStatus status, const BenchmarkFile *file);
#endif
