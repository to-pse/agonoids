/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef AGONOIDS_AUTOPILOT_H
#define AGONOIDS_AUTOPILOT_H
#include <stdint.h>
#include <stdbool.h>
typedef struct {int32_t x,y; int16_t vx,vy; uint8_t life,kind,variant;} Body;
typedef struct {Body b; uint8_t angle,cool,thrust,shield;} Ship;
typedef enum { AUTO_OFF, AUTO_EVADE, AUTO_FIRE, AUTO_FULL } AutoMode;
typedef enum { AUTO_FAST, AUTO_RELAXED, AUTO_SLOW } AutoTiming;
typedef struct {AutoTiming timing; unsigned wait; int angle; unsigned evade_wait; int escape_angle; bool emergency; unsigned turn_phase; unsigned turn_lock, turn_direction;} AutoPilot;
void auto_reset(AutoPilot *p);
void auto_set_timing(AutoPilot *p,AutoTiming timing);
unsigned auto_shot_delay(AutoMode mode,AutoTiming timing);
unsigned auto_fire(AutoPilot *p,const Ship *s,const Body *rocks,unsigned count,const Body *ufo,unsigned manual,const int16_t *dx,const int16_t *dy);
const char *auto_name(AutoMode mode);
unsigned auto_control(AutoPilot *p,AutoMode mode,const Ship *s,const Body *rocks,unsigned count,const Body *ufo,const Body *enemy,unsigned enemies,unsigned manual,bool hyperspace_ready,const int16_t *dx,const int16_t *dy);
#endif
