/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef HIGHSCORE_H
#define HIGHSCORE_H
#include <agonvec/scores.h>

#define HS_COUNT 10
extern av_scores highscores;

void hs_load(void);
/* The inserted rank survives a failed save, just like the RAM entry. */
bool hs_insert(const char name[3], uint32_t score, int *rank);
#endif
