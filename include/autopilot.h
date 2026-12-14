/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef AGONOIDS_AUTOPILOT_H
#define AGONOIDS_AUTOPILOT_H
#include <stdint.h>
#include <stdbool.h>
typedef struct {int32_t x,y; int16_t vx,vy; uint8_t life,kind,variant;} Body;
typedef struct {Body b; uint8_t angle,cool,thrust,shield;} Ship;
typedef enum { AUTO_OFF, AUTO_FIRE } AutoMode;
typedef struct {unsigned wait; int angle;} AutoPilot;
void auto_reset(AutoPilot *p);
unsigned auto_fire(AutoPilot *p,const Ship *s,const Body *rocks,unsigned count,const Body *ufo,unsigned manual,const int16_t *dx,const int16_t *dy);
#endif
