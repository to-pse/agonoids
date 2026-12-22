/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef VECTORFONT_H
#define VECTORFONT_H
#include <agonvec/vdp.h>
/* Supported heights: 12, 20, 32, 48 pixels. Coordinates: top-left, Y down. */
enum { FONT_BASE = 5200 };
bool vectorfont_init(av_vdp *transport);
bool vectorfont_shutdown(void);
unsigned vectorfont_width(unsigned size, const char *text);
/* After successful setup only. Reserve 3 + 12*strlen(text) bytes. */
uint8_t *vectorfont_append(uint8_t *p,int x,int y,unsigned size,unsigned color,const char *text);
#endif
