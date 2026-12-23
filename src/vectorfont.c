/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "../include/vectorfont.h"
#include <agonvec/text_resident.h>
#include <string.h>

static const uint8_t heights[] = {12, 20, 32, 48};
static av_text_field fields[sizeof heights];
_Static_assert(AV_TEXT_ALL == 47 && FONT_BASE + sizeof heights * AV_TEXT_ALL == 5388,
               "Exclusive glyph range 5200..5387");

bool vectorfont_init(av_vdp *transport, const av_display *display)
{
    for (unsigned i = 0; i < sizeof heights; ++i) {
        if (!av_text_resident_init_exclusive(&fields[i], transport,
                FONT_BASE + i * AV_TEXT_ALL, display, heights[i], AV_TEXT_ALL))
            return false;
    }
    return true;
}

bool vectorfont_shutdown(void)
{
    /* EMPTY is a no-op; a partial bank releases only its submitted prefix. */
    for (unsigned i = sizeof heights; i; --i)
        if (!av_resident_release(&fields[i-1].bank)) return false;
    return true;
}

static const av_text_field *field(unsigned size)
{
    for (unsigned i = 0; i < sizeof heights; ++i)
        if (heights[i] == size) return &fields[i];
    return &fields[0];
}

unsigned vectorfont_width(unsigned size, const char *text)
{
    const av_text_size *s = &field(size)->size;
    size_t n = strlen(text);
    if (!n || n > AV_FONT_MAX_LENGTH) return 0;
    /* The writer rounds cell origins and local stroke coordinates separately. */
    return av_display_dx(&s->display, av_font_cell_x(&s->metrics, n-1))
         + s->x[AV_FONT_GRID_WIDTH];
}

uint8_t *vectorfont_append(uint8_t *p, int x, int y, unsigned size, unsigned color, const char *text)
{
    /* Keep the game's integer origins, including (640-width)/2. Each
     * visible cell uses one MOVE and one CALL directly in the frame. */
    av_text_layout layout = {x, y, 0, AV_ANCHOR_START, AV_ANCHOR_START, AV_TEXT_QUESTION};
    av_plot_writer out;
    size_t n = strlen(text);
    if (!av_plot_init(&out, p + 3, 12 * n) ||
        av_text_field_write(&out, field(size), &layout, text, n) != AV_TEXT_OK)
        return p;
    p[0] = 18;
    p[1] = 0;
    p[2] = color;
    return out.next;
}
