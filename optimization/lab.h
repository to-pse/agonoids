/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OPT_LAB_H
#define OPT_LAB_H
#include "collision.h"
#include "probes.h"

typedef struct { Body a, b; int r; uint8_t expected; } Sample;
typedef struct { int32_t x; uint32_t u; int32_t q, floor_q; uint32_t uq; } Scalar;

extern unsigned long checked;
extern const char *failure;
int verify(void);

/* The timed code and test driver stay at -Oz; only the kernels vary. */
#ifdef AGONDEV
typedef unsigned Batch(unsigned repetitions);
typedef struct { const char *name; Batch *run; } Method;
extern const Method collision_methods[], division_methods[];
extern unsigned dataset;
const char *dataset_name(unsigned index);
#endif
#endif
