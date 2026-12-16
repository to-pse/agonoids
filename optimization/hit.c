/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Valid inputs: normalized Q8 positions and 0 <= r <= 50.
 * The Body layout and calling convention are identical for every variant.
 */
#include "collision.h"

/* Original src/main.c:86 with external linkage and a unique symbol. */
int hit_ref(const Body *a,const Body *b,int r){int x=(int)((a->x-b->x)/Q),y=(int)((a->y-b->y)/Q);if(x>320)x-=640;if(x< -320)x+=640;if(y>240)y-=480;if(y< -240)y+=480;if(x>r||x< -r||y>r||y< -r)return 0;return x*x+y*y<=r*r;}

static inline int toward_zero(int32_t d) {
    /* Arithmetic right shift on AgonDev and the host compilers tested. */
    return (int)((d + (d < 0 ? 255 : 0)) >> 8);
}

static inline __attribute__((always_inline)) int circle(int x, int y, int r) {
    if (x > 320) x -= 640;
    if (x < -320) x += 640;
    if (y > 240) y -= 480;
    if (y < -240) y += 480;
    if (x > r || x < -r || y > r || y < -r) return 0;
    return x*x + y*y <= r*r;
}

int hit_bias(const Body *a, const Body *b, int r) {
    return circle(toward_zero(a->x - b->x), toward_zero(a->y - b->y), r);
}

/* Retain division; isolate the effect of rejecting on X before computing Y. */
int hit_early(const Body *a, const Body *b, int r) {
    int x = (int)((a->x - b->x) / Q);
    if (x > 320) x -= 640;
    if (x < -320) x += 640;
    if (x > r || x < -r) return 0;
    int y = (int)((a->y - b->y) / Q);
    if (y > 240) y -= 480;
    if (y < -240) y += 480;
    if (y > r || y < -r) return 0;
    return x*x + y*y <= r*r;
}

int hit_native(const Body *a, const Body *b, int r) {
    /* Narrow before subtracting. A suffix L here would undo the experiment. */
    int x = ((int)a->x - (int)b->x) / 256;
    int y = ((int)a->y - (int)b->y) / 256;
    return circle(x, y, r);
}

int hit_combo(const Body *a, const Body *b, int r) {
    return hit_combined(a,b,r);
}

int hit_empty(const Body *a, const Body *b, int r) {
    (void)a; (void)b; (void)r;
    return 0;
}
