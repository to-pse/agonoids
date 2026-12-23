/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef AGONOIDS_SOUND_H
#define AGONOIDS_SOUND_H
#include <agonvec/vdp.h>
bool sound_init(av_vdp *transport);
bool sound_shutdown(void);
bool sound_flush(void);
void sound_tick(void);
void sound_pulse_tick(unsigned mass,unsigned initial,int last);
void sound_pulse_stop(void);
void sound_thrust(unsigned player,int active);
void sound_thrust_stop(unsigned player);
void sound_shoot(void);
void sound_hit(uint8_t kind);
void sound_explosion(void);
void sound_extra_life(void);
void sound_ufo_start(bool small,unsigned frequency);
void sound_ufo_frequency(unsigned frequency);
void sound_ufo_stop(void);
void sound_ufo_shoot(void);
void sound_hyperspace(void);
#endif
