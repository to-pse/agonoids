/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <assert.h>
#include "../include/autopilot.h"
#include "../include/geometry_tables.h"
int main(void){
 AutoPilot p; Ship s={0}; Body r={0},u={0};
 auto_reset(&p);assert(auto_fire(&p,&s,&r,1,&u,31,dx,dy)==3);
 r.life=1;r.y=100L*256;auto_reset(&p);assert(auto_fire(&p,&s,&r,1,&u,0,dx,dy)==16);
 r.y=0;r.x=100L*256;auto_reset(&p);assert(auto_fire(&p,&s,&r,1,&u,0,dx,dy)==4);
 r.x=630L*256;auto_reset(&p);assert(auto_fire(&p,&s,&r,1,&u,0,dx,dy)==8);
 return 0;
}
