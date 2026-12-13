/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef AGONOIDS_TEXTFORMAT_H
#define AGONOIDS_TEXTFORMAT_H
#include <stddef.h>
typedef struct { char *next; size_t remaining; } TextFormat;
void text_begin(TextFormat *t, char *buffer, size_t size);
void text_add(TextFormat *t, const char *s);
void text_uint(TextFormat *t, unsigned long value, unsigned width, char pad);
#endif
