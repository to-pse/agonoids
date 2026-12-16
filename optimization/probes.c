/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "probes.h"

/* Distinct external symbols, compiled separately from the benchmark (no LTO).
 * Signed raw shift is an intentionally inequivalent, floor-rounding control.
 * mag handles even INT_MIN: negate modulo 2^W before the logical shift.
 */
#define DEFINE(W,S,U) \
    S s##W##_empty(S x) { return x; } \
    S s##W##_div(S x)   { return x / 256; } \
    U u##W##_div(U x)   { return x / 256u; } \
    S s##W##_raw(S x)   { return x >> 8; } \
    U u##W##_shift(U x) { return x >> 8; } \
    S s##W##_bias(S x)  { return (x + (x < 0 ? 255 : 0)) >> 8; } \
    S s##W##_mag(S x) { \
        U m = x < 0 ? (U)(0u - (U)x) : (U)x; \
        S q = (S)(m >> 8); \
        return x < 0 ? -q : q; \
    } \
    S s##W##_d2(S x)    { return x / 2; } \
    U u##W##_d2(U x)    { return x / 2u; } \
    S s##W##_d16(S x)   { return x / 16; } \
    U u##W##_d16(U x)   { return x / 16u; } \
    S s##W##_d1024(S x) { return x / 1024; } \
    U u##W##_d1024(U x) { return x / 1024u; }
WIDTHS(DEFINE)
