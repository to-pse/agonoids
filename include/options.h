/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef OPTIONS_H
#define OPTIONS_H
#include <stdint.h>
#include <stdbool.h>
#include <agonvec/config.h>
#include "autopilot.h"
typedef struct {
 bool diagnostics,damping,sound,highscore,seed_set,ufo,hyperspace;
 unsigned start_wave,lives;
 uint16_t seed;
 AutoMode auto_mode;
 AutoTiming auto_timing;
 bool hyperspace_down;
} GameOptions;
extern GameOptions options;
extern av_config resolved_config; /* Startup snapshot for display and reporting. */
#ifdef AGONOIDS_DEVELOPMENT
#include <agonvec/benchmark.h>
extern av_benchmark_result benchmark_config; /* NULL profile for interactive play */
#define BENCHMARK_STEM "agonoids-bench-v2"
typedef struct {
 GameOptions game;
 bool sound_set,mode_set,timing_set,wave_set,lives_set;
 bool diagnostics_set,highscore_set,ufo_set,damping_set,hyperspace_set;
 av_aspect aspect;
 uint32_t steps;
 const char *selection,*directory; /* borrowed argv or literal; NULL disables export */
} BenchmarkRequest;
extern BenchmarkRequest benchmark_request;
#endif
int options_parse(int argc,char **argv);
#endif
