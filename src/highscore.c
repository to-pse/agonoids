/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "../include/highscore.h"
#include <agonvec/scorestore.h>

av_scores highscores;
static av_score_entry entries[HS_COUNT];
/* The game's eight-byte ID needs 188 bytes for ten places. */
static char work[AV_SCORECODEC_BUFFER_SIZE(HS_COUNT) - AV_SCORECODEC_GAME_MAX + sizeof "AGONOIDS" - 1];
static const av_scorestore store = {
    "AGONOIDS", "/agonoids.his", "/agonoids.bak", "/agonoids.tmp", work, sizeof work
};

void hs_load(void)
{
    /* No usable copy at startup leaves an empty table. */
    av_scores_init(&highscores, entries, HS_COUNT);
    av_scorestore_load(&store, &highscores, NULL);
}

bool hs_insert(const char name[3], uint32_t score, int *rank)
{
    *rank = av_scores_insert(&highscores, score, name);
    return *rank >= 0 && av_scorestore_save(&store, &highscores) == AV_SCORESTORE_OK;
}
