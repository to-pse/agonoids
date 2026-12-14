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
 /* Safe cruise, manual passthrough, and no firing in EVADE. */
 r=(Body){0};auto_reset(&p);
 assert(auto_control(&p,AUTO_OFF,&s,&r,1,&u,&r,0,31,true,dx,dy)==31);
 assert(auto_control(&p,AUTO_EVADE,&s,&r,1,&u,&r,0,31,true,dx,dy)==1);
 /* Approaching rock ahead: turn away; no emergency until imminent. */
 r=(Body){.y=80L*256,.vy=-200,.life=1};auto_reset(&p);
 assert(auto_control(&p,AUTO_EVADE,&s,&r,1,&u,&r,0,0,false,dx,dy)==8);
 /* Immediate overlap, hyperspace available or unavailable. */
 r.y=10L*256;auto_reset(&p);
 assert(auto_control(&p,AUTO_FULL,&s,&r,1,&u,&r,0,0,true,dx,dy)==2);
 auto_reset(&p);assert(!(auto_control(&p,AUTO_FULL,&s,&r,1,&u,&r,0,0,false,dx,dy)&2));
 /* Across the seam, an enemy projectile is an imminent threat. */
 r=(Body){.x=635L*256,.life=20};auto_reset(&p);
 assert(auto_control(&p,AUTO_EVADE,&s,&r,0,&u,&r,1,0,true,dx,dy)==2);
 /* Safe FULL mode retains the original aiming and firing. */
 r=(Body){.y=200L*256,.life=1};auto_reset(&p);
 assert(auto_control(&p,AUTO_FULL,&s,&r,1,&u,&r,0,0,true,dx,dy)==17);
 /* Timing profiles: original six ticks, relaxed twenty ticks. */
 auto_set_timing(&p,AUTO_FAST);auto_fire(&p,&s,&r,1,&u,0,dx,dy);assert(p.wait==5);
 auto_set_timing(&p,AUTO_RELAXED);auto_fire(&p,&s,&r,1,&u,0,dx,dy);assert(p.wait==19);
 for(unsigned i=0;i<19;i++)auto_fire(&p,&s,&r,1,&u,0,dx,dy);
 assert(p.wait==0);auto_fire(&p,&s,&r,1,&u,0,dx,dy);assert(p.wait==19);
 auto_set_timing(&p,AUTO_RELAXED);auto_control(&p,AUTO_EVADE,&s,&r,1,&u,&r,0,0,true,dx,dy);assert(p.evade_wait==19);
 assert(auto_shot_delay(AUTO_OFF,AUTO_RELAXED)==10);
 assert(auto_shot_delay(AUTO_FULL,AUTO_FAST)==10);
 assert(auto_shot_delay(AUTO_FIRE,AUTO_RELAXED)==15);
 assert(auto_shot_delay(AUTO_FULL,AUTO_RELAXED)==15);
 /* Relaxed turns alternate; opposite requests wait for the lock. */
 r=(Body){.x=100L*256,.life=1};auto_set_timing(&p,AUTO_RELAXED);
 assert(auto_control(&p,AUTO_FIRE,&s,&r,1,&u,&r,0,0,true,dx,dy)==4);
 assert(auto_control(&p,AUTO_FIRE,&s,&r,1,&u,&r,0,0,true,dx,dy)==0);
 p.angle=16; /* opposite turn request while cached plan remains active */
 assert(!(auto_control(&p,AUTO_FIRE,&s,&r,1,&u,&r,0,0,true,dx,dy)&12));
 for(unsigned i=0;i<17;i++)auto_control(&p,AUTO_FIRE,&s,&r,1,&u,&r,0,0,true,dx,dy);
 p.angle=16;p.wait=2;
 assert(auto_control(&p,AUTO_FIRE,&s,&r,1,&u,&r,0,0,true,dx,dy)&8);
 /* Emergency turns are not pulsed, even without hyperspace. */
 auto_set_timing(&p,AUTO_RELAXED);r=(Body){.x=10L*256,.life=1};
 unsigned b=auto_control(&p,AUTO_EVADE,&s,&r,1,&u,&r,0,0,false,dx,dy);
 assert(p.emergency&&(b&12));
 assert(auto_control(&p,AUTO_EVADE,&s,&r,1,&u,&r,0,0,false,dx,dy)==b);
 /* SLOW: 30-tick planning and shot cooldown, one turn in three. */
 auto_set_timing(&p,AUTO_SLOW);r=(Body){.x=100L*256,.life=1};
 for(unsigned i=0;i<9;i++){
  unsigned b=auto_control(&p,AUTO_FIRE,&s,&r,1,&u,&r,0,0,true,dx,dy);
  assert((b&12)==(i%3==0?4:0));
 }
 assert(p.wait==21);assert(p.turn_lock==22);
 assert(auto_shot_delay(AUTO_FULL,AUTO_SLOW)==30);
 assert(auto_shot_delay(AUTO_OFF,AUTO_SLOW)==10);
 auto_set_timing(&p,AUTO_SLOW);r=(Body){.x=10L*256,.life=1};
 unsigned slow_b=auto_control(&p,AUTO_EVADE,&s,&r,1,&u,&r,0,0,false,dx,dy);
 assert(p.emergency&&(slow_b&12)&&p.evade_wait==29);
 assert(auto_control(&p,AUTO_EVADE,&s,&r,1,&u,&r,0,0,false,dx,dy)==slow_b);
 return 0;
}
