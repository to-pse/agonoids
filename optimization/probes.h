/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OPT_PROBES_H
#define OPT_PROBES_H

#include <stdint.h>
#ifdef AGONDEV
int32_t s32_adl(int32_t x);
#endif

/* Deliberately use the ABI's native int (24 bits on the target). */
#define WIDTHS(X) X(16,int16_t,uint16_t) X(24,int,unsigned) X(32,int32_t,uint32_t)
#define DECLARE(W,S,U) \
    S s##W##_empty(S); \
    S s##W##_div(S);   U u##W##_div(U); \
    S s##W##_raw(S);   U u##W##_shift(U); \
    S s##W##_bias(S);  S s##W##_mag(S); \
    S s##W##_d2(S);    U u##W##_d2(U); \
    S s##W##_d16(S);   U u##W##_d16(U); \
    S s##W##_d1024(S); U u##W##_d1024(U);
WIDTHS(DECLARE)
#undef DECLARE
#endif
