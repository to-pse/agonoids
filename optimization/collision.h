/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OPT_COLLISION_H
#define OPT_COLLISION_H

#include "../include/hit.h"

#ifdef AGONDEV
#define ASM_VARIANT(X) X(adl)
#else
#define ASM_VARIANT(X)
#endif

#define VARIANTS(X) X(ref) X(bias) X(early) X(native) X(combo) ASM_VARIANT(X)
#define DECLARE(name) Hit hit_##name;
VARIANTS(DECLARE)
#undef DECLARE
Hit hit_empty;

#endif
