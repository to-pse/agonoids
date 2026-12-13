/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef HIGHSCORE_H
#define HIGHSCORE_H
#define HS_COUNT 10
typedef struct { char name[4]; unsigned long score; } Highscore;
extern Highscore highscores[HS_COUNT];
extern const char initials_charset[];
extern const unsigned initials_charset_count;
void hs_load(void);
int hs_rank(unsigned long score);
int hs_insert(const char *name,unsigned long score);
#endif
