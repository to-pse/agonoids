/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "lab.h"
#include "vectors.inc"

unsigned long checked;
const char *failure;

static int compare(const Body *a, const Body *b, int r, int expected) {
    ++checked;
#define CHECK(name) if (hit_##name(a,b,r) != expected) { failure = #name; return 0; }
    VARIANTS(CHECK)
#undef CHECK
    return 1;
}

static int delta(int32_t x, int32_t y, int r) {
    Body a = {.x = x < 0 ? 0 : x, .y = y < 0 ? 0 : y};
    Body b = {.x = x < 0 ? -x : 0, .y = y < 0 ? -y : 0};
    return compare(&a, &b, r, hit_ref(&a, &b, r));
}

/* Test both signs, subpixels around both direct and folded boundaries,
 * half spans, extreme legal coordinates, and non-axial points. */
static int boundaries(int r) {
    static const int offsets[] = {-255, -1, 0, 1, 255};
    int xs[] = {0, 1, r, r+1, 319, 320, 321, 639-r, 640-r, 639};
    int ys[] = {0, 1, r, r+1, 239, 240, 241, 479-r, 480-r, 479};
    for (unsigned i=0; i<10; ++i) {
        for (unsigned j=0; j<5; ++j) {
            int32_t x = xs[i]*256L + offsets[j];
            int32_t y = ys[i]*256L + offsets[j];
            for (int sign=-1; sign<=1; sign+=2) {
                if (x >= 0 && x < 640L*256 &&
                    (!delta(sign*x,0,r) || !delta(sign*x,-r*128L,r))) return 0;
                if (y >= 0 && y < 480L*256 &&
                    (!delta(0,sign*y,r) || !delta(r*128L,sign*y,r))) return 0;
            }
        }
    }
    for (int x=0; x<=r; ++x) {
        int y = r;
        while (x*x+y*y > r*r) --y;
        if (!delta(x*256L+255,-y*256L-255,r) ||
            !delta(-x*256L,(y+1)*256L,r) ||
            !delta((640L-x)*256-1,-((480L-y)*256-1),r)) return 0;
    }
    return 1;
}

int verify(void) {
    checked = 0;
    failure = "none";
    for (unsigned i=0; i<N; ++i) {
#define CHECK_WIDTH(W,S,U) do { \
        const Scalar *p = &inputs##W[i]; \
        S x = (S)p->x; U u = (U)p->u; \
        if (s##W##_div(x) != p->q || s##W##_bias(x) != p->q || \
            s##W##_mag(x) != p->q || s##W##_raw(x) != p->floor_q || \
            u##W##_div(u) != p->uq || u##W##_shift(u) != p->uq) { \
            failure = "Q" #W; checked = i; return 0; \
        } \
    } while (0);
        WIDTHS(CHECK_WIDTH)
#undef CHECK_WIDTH
#ifdef AGONDEV
        if (s32_adl(inputs32[i].x) != inputs32[i].q) {
            failure = "Q32 ADL"; checked = i; return 0;
        }
#endif
    }
    for (unsigned s=0; s<SETS; ++s) {
        for (unsigned i=0; i<N; ++i) {
            const Sample *p = &samples[s][i];
            if (!compare(&p->a,&p->b,p->r,p->expected) ||
                !compare(&p->b,&p->a,p->r,p->expected)) return 0;
        }
    }
    for (int r=0; r<=50; ++r)
        if (!boundaries(r)) return 0;
    return 1;
}

#ifndef AGONDEV
#include <stdio.h>

static uint32_t state = 0xdecafbad;
static int32_t coord(unsigned span) {
    state = state * 1664525u + 1013904223u;
    return (int32_t)((state >> 8) % span);
}

static int exhaustive(void) {
    /* Every possible signed Q8 difference on each axis at every radius. */
    for (int r=0; r<=50; ++r) {
        for (int32_t d=1-640*256; d<640*256; ++d)
            if (!delta(d,0,r)) return 0;
        for (int32_t d=1-480*256; d<480*256; ++d)
            if (!delta(0,d,r)) return 0;
        /* All accepted box coordinates, also folded at both seams. */
        for (int x=0; x<=r; ++x)
            for (int y=0; y<=r; ++y)
                if (!delta(x*256+255,-y*256-1,r) ||
                    !delta(x ? (640-x)*256+255 : 0, y ? (480-y)*256+1 : 0,r)) return 0;
    }
    for (unsigned i=0; i<1000000; ++i) {
        Body a = {0}, b = {0};
        a.x = coord(640*256); a.y = coord(480*256);
        b.x = coord(640*256); b.y = coord(480*256);
        int r = coord(51);
        if (!compare(&a,&b,r,hit_ref(&a,&b,r))) return 0;
    }
    for (int x=-32768; x<=32767; ++x) {
        if (s16_bias(x) != x/256 || s16_mag(x) != x/256 ||
            s16_div(x) != x/256 || u16_div((uint16_t)x) != (uint16_t)x/256u) {
            failure = "16-bit sweep"; return 0;
        }
    }
    return 1;
}

int main(void) {
    if (!verify() || !exhaustive()) {
        fprintf(stderr,"FAIL %s at %lu\n", failure, checked);
        return 1;
    }
    printf("PASS %lu collision cases, 3 x %d Q8 vectors, 65536 short inputs\n",checked,N);
    return 0;
}
#else
unsigned dataset;
const char *dataset_name(unsigned i) { return i < SETS ? names[i] : NULL; }

/* Separate translation units, direct calls, fixed input order and an observed
 * checksum. Empty controls pay the same loop and out-of-line call overhead. */
#define HIT_BATCH(name) \
    static unsigned batch_##name(unsigned reps) { \
        const Sample *row = samples[dataset]; \
        unsigned sum = 0; \
        do { \
            for (unsigned i=0; i<N; ++i) \
                sum += hit_##name(&row[i].a,&row[i].b,row[i].r); \
        } while (--reps); \
        return sum; \
    }
HIT_BATCH(empty)
VARIANTS(HIT_BATCH)
#define HIT_ROW(name) {#name,batch_##name},
const Method collision_methods[] = {HIT_ROW(empty) VARIANTS(HIT_ROW) {NULL,NULL}};

#define SCALAR_BATCH(W,F,T,field) \
    static unsigned batch_##F(unsigned reps) { \
        unsigned sum = 0; \
        do { \
            for (unsigned i=0; i<N; ++i) \
                sum += (unsigned)F((T)inputs##W[i].field); \
        } while (--reps); \
        return sum; \
    }
#define Q_BATCHES(W,S,U) \
    SCALAR_BATCH(W,s##W##_empty,S,x) SCALAR_BATCH(W,s##W##_div,S,x) \
    SCALAR_BATCH(W,u##W##_div,U,u)   SCALAR_BATCH(W,s##W##_raw,S,x) \
    SCALAR_BATCH(W,u##W##_shift,U,u) SCALAR_BATCH(W,s##W##_bias,S,x) \
    SCALAR_BATCH(W,s##W##_mag,S,x)
WIDTHS(Q_BATCHES)
#define Q_ROW(W,S,U) \
    HIT_ROW(s##W##_empty) HIT_ROW(s##W##_div) HIT_ROW(u##W##_div) \
    HIT_ROW(s##W##_raw) HIT_ROW(u##W##_shift) HIT_ROW(s##W##_bias) HIT_ROW(s##W##_mag)
const Method division_methods[] = {WIDTHS(Q_ROW) {NULL,NULL}};
#endif
