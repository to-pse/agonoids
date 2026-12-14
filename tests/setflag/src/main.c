/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: MIT */
#include <stdint.h>
#include <stdio.h>
#include <limits.h>
unsigned char observed[18];
extern void probe(unsigned flags);
static unsigned failures;
static unsigned long cases;
static unsigned long read24(unsigned i) {
    return (unsigned long)observed[i] | ((unsigned long)observed[i+1]<<8) | ((unsigned long)observed[i+2]<<16);
}
#define TEST(T,NAME,MIN,MAX) \
static volatile T NAME##_a, NAME##_b; \
static void NAME(void) { \
    static const T v[]={MIN,MIN+1,-1024,-1,0,1,1024,MAX-1,MAX}; \
    for(unsigned i=0;i<9;i++) for(unsigned j=0;j<9;j++) { \
        NAME##_a=v[i]; NAME##_b=v[j]; \
        unsigned got=(NAME##_a<NAME##_b) | ((NAME##_a>NAME##_b)<<1) | ((NAME##_a<=NAME##_b)<<2) | ((NAME##_a>=NAME##_b)<<3); \
        unsigned expected=(i<j) | ((i>j)<<1) | ((i<=j)<<2) | ((i>=j)<<3); \
        ++cases; if(got!=expected) { ++failures; puts(#NAME " comparison FAIL"); } \
    } \
}
TEST(int16_t,test16,INT16_MIN,INT16_MAX)
TEST(int,test24,INT_MIN,INT_MAX)
TEST(int32_t,test32,INT32_MIN,INT32_MAX)
int main(void) {
    puts("Implementation revision: 003");
    if(sizeof(int)!=3) { puts("Expected 24-bit int"); return 1; }
    for(unsigned f=0;f<256;f++) {
        probe(f); ++cases;
        /* Bits 3 and 5 are undocumented; do not require their preservation. */
        unsigned expected=f ^ ((f&4)?128:0);
        if(((observed[15]^expected)&0xd7) || observed[16]!=0x5a ||
           read24(0)!=0x123456UL || read24(3)!=0x234567UL ||
           read24(6)!=0x345678UL || read24(9)!=0x456789UL || read24(12)!=0x56789aUL) {
            ++failures; puts("Flag/register probe FAIL");
        }
    }
    test16(); test24(); test32();
    if(failures) { puts("SETFLAG TEST FAILED"); return 1; }
    if(cases!=499) { puts("Unexpected case count"); return 1; }
    puts("PASS: 256 flag/register probes + 243 comparison cases");
    return 0;
}
