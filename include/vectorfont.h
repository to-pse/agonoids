/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef VECTORFONT_H
#define VECTORFONT_H
#include <agonvec/display.h>
#include <agonvec/vdp.h>
/* Supported heights: 12, 20, 32, 48 pixels. Coordinates: top-left, Y down. */
enum { FONT_BASE = 5200 };
bool vectorfont_init(av_vdp *transport,const av_display *display);
bool vectorfont_shutdown(void);
/* Raster span, using the same rounding as the prepared glyphs and cells. */
unsigned vectorfont_width(unsigned size, const char *text);
/* After successful setup only. Reserve 3 + 12*strlen(text) bytes. */
uint8_t *vectorfont_append(uint8_t *p,int x,int y,unsigned size,unsigned color,const char *text);
#endif
