/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef OPTIONS_H
#define OPTIONS_H
#include <stdint.h>
#include <stdbool.h>
#include <agonvec/config.h>
#include "autopilot.h"
typedef struct { bool diagnostics,damping,sound,highscore,seed_set,ufo,hyperspace; unsigned start_wave,lives; uint16_t seed; AutoMode auto_mode; AutoTiming auto_timing; } GameOptions;
extern GameOptions options;
extern av_config resolved_config; /* Startup snapshot; rendering remains 4:3. */
#ifdef AGONOIDS_DEVELOPMENT
#include <agonvec/benchmark.h>
extern av_benchmark_result benchmark_config; /* NULL profile for interactive play */
#endif
int options_parse(int argc,char **argv);
#endif
