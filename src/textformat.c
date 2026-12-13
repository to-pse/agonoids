/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../include/textformat.h"
#include <limits.h>
void text_begin(TextFormat *t, char *buffer, size_t size) {
    t->next=buffer; t->remaining=size;
    if(size) *buffer=0;
}
static void text_char(TextFormat *t, char c) {
    if(t->remaining>1) { *t->next++=c; *t->next=0; --t->remaining; }
}
void text_add(TextFormat *t, const char *s) {
    while(*s) text_char(t,*s++);
}
void text_uint(TextFormat *t, unsigned long value, unsigned width, char pad) {
    char digits[sizeof(unsigned long)*CHAR_BIT]; unsigned n=0;
    do { digits[n++]=(char)('0'+value%10); value/=10; } while(value);
    while(width>n) { text_char(t,pad); --width; }
    while(n) text_char(t,digits[--n]);
}
