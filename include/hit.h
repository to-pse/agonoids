/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef AGONOIDS_HIT_H
#define AGONOIDS_HIT_H

#include "autopilot.h"
#include <limits.h>
#include <stddef.h>

#define Q 256L
#define W (640L*Q)
#define H (480L*Q)
#define HIT_ROCK(kind) (28-9*(kind))
#define HIT_SHIP_ROCK(kind) (36-9*(kind))
#define HIT_UFO_ROCK(kind,small) (HIT_ROCK(kind)+((small)?11:22))
#define HIT_SHOT_UFO(small) ((small)?12:23)
#define HIT_SHIP_UFO(small) ((small)?20:30)
#define HIT_SHIP_ENEMY 10
#define HIT_MAX_RADIUS 50

/* Callers supply normalized coordinates, rock kinds 0..2 and nonnegative
 * radii. The assembler loads three bytes per position and squares bytes
 * only after both folded axis distances have passed the radius check. */
_Static_assert(Q == 256 && W == 163840L && H == 122880L, "hit requires 640x480 Q8");
_Static_assert(INT_MAX >= W-1 && INT_MAX >= H-1, "signed differences must fit int");
_Static_assert(HIT_MAX_RADIUS == 50 && HIT_MAX_RADIUS < 240 &&
               2L*HIT_MAX_RADIUS*HIT_MAX_RADIUS <= UINT16_MAX,
               "check hit radius, fold and MLT bounds");
#define HIT_FITS(r) ((r) >= 0 && (r) <= HIT_MAX_RADIUS)
_Static_assert(HIT_FITS(HIT_ROCK(0)) && HIT_FITS(HIT_ROCK(2)) &&
               HIT_FITS(HIT_SHIP_ROCK(0)) && HIT_FITS(HIT_SHIP_ROCK(2)) &&
               HIT_FITS(HIT_UFO_ROCK(0,0)) && HIT_FITS(HIT_UFO_ROCK(2,0)) &&
               HIT_FITS(HIT_UFO_ROCK(0,1)) && HIT_FITS(HIT_UFO_ROCK(2,1)) &&
               HIT_FITS(HIT_SHOT_UFO(0)) && HIT_FITS(HIT_SHOT_UFO(1)) &&
               HIT_FITS(HIT_SHIP_UFO(0)) && HIT_FITS(HIT_SHIP_UFO(1)) &&
               HIT_FITS(HIT_SHIP_ENEMY), "collision radius outside tested range");
#undef HIT_FITS

typedef int Hit(const Body *, const Body *, int);
#ifdef AGONDEV
_Static_assert(CHAR_BIT == 8 && sizeof(int) == 3 && sizeof(void *) == 3 &&
               sizeof(Hit *) == 3 && sizeof(long) == 4 && INT_MAX == 8388607,
               "AgonDev ADL: three-byte stack slots, pointers and int required");
_Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__, "hit_adl requires little endian");
_Static_assert(offsetof(Body,x) == 0 && offsetof(Body,y) == 4 &&
               sizeof(((Body *)0)->x) == 4 && sizeof(((Body *)0)->y) == 4 &&
               sizeof(Body) == 15, "check hit_adl Body offsets and layout");
Hit hit_adl;
#endif

/* Portable C alternative for targets with at least 24-bit int.
 * |trunc(d/256)| = floor(|d|/256). Fold only AFTER discarding the fraction. */
static inline unsigned hit_pixels(int d) {
    return (unsigned)(d < 0 ? -d : d) >> 8;
}

static inline int hit_combined(const Body *a, const Body *b, int r) {
    unsigned x = hit_pixels((int)a->x - (int)b->x);
    if (x > 320) x = 640 - x;
    if (x > (unsigned)r) return 0;
    unsigned y = hit_pixels((int)a->y - (int)b->y);
    if (y > 240) y = 480 - y;
    if (y > (unsigned)r) return 0;
    return x*x + y*y <= (unsigned)(r*r);
}
#endif
