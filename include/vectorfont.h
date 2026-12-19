/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef VECTORFONT_H
#define VECTORFONT_H
#include <stdint.h>
/* Supported heights: 12, 20, 32, 48 pixels. Coordinates: top-left, Y down. */
void vectorfont_init(void);
void vectorfont_shutdown(void);
unsigned vectorfont_width(unsigned size, const char *text);
/* Appends commands to caller's frame; reserve 3 + 12*strlen(text) bytes. */
uint8_t *vectorfont_append(uint8_t *p,int x,int y,unsigned size,unsigned color,const char *text);
void vectorfont_draw(int x,int y,unsigned size,unsigned color,const char *text);
#endif
