/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../include/textformat.h"
#include <assert.h>
#include <string.h>
int main(void) {
 char b[32]; TextFormat t;
 text_begin(&t,b,sizeof b); text_uint(&t,0,6,'0'); assert(!strcmp(b,"000000"));
 text_begin(&t,b,sizeof b); text_uint(&t,4294967295UL,6,'0'); assert(!strcmp(b,"4294967295"));
 text_begin(&t,b,sizeof b); text_add(&t,"AUTO SAVE IN "); text_uint(&t,9,2,' '); text_add(&t," SEC"); assert(!strcmp(b,"AUTO SAVE IN  9 SEC"));
 text_begin(&t,b,4); text_uint(&t,123456,0,' '); assert(!strcmp(b,"123"));
 text_begin(&t,b,1); text_add(&t,"X"); assert(!strcmp(b,""));
 text_begin(&t,0,0); text_uint(&t,42,0,' ');
 return 0;
}
