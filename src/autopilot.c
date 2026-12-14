/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../include/autopilot.h"
static int32_t wrap(int32_t v,int32_t span){while(v>span/2)v-=span;while(v< -span/2)v+=span;return v;}
static int magnitude(int x,int y){if(x<0)x=-x;if(y<0)y=-y;return x>y?x+y/2:y+x/2;}
void auto_reset(AutoPilot *p){p->wait=0;p->angle=-1;}
static int aim(const Ship *s,const Body *rocks,unsigned count,const Body *ufo,const int16_t *dx,const int16_t *dy){
 const Body *target=0;int best=32767;
 for(unsigned i=0;i<=count;i++){
  const Body *b=i==count?ufo:&rocks[i];if(!b->life)continue;
  int x=(int)(wrap(b->x-s->b.x,640L*256)/256),y=(int)(wrap(b->y-s->b.y,480L*256)/256);
  int cost=magnitude(x,y);if(i==count)cost-=48;
  if(cost<best){best=cost;target=b;}
 }
 if(!target)return -1;
 int32_t x=wrap(target->x-s->b.x,640L*256),y=wrap(target->y-s->b.y,480L*256);
 int32_t vx=(int32_t)target->vx-s->b.vx,vy=(int32_t)target->vy-s->b.vy;
 int t=magnitude((int)(x/256),(int)(y/256))/8;
 /* Two bounded lead refinements; approximate flight time, not an exact intercept. */
 for(unsigned i=0;i<2;i++){
  if(t>85)t=85;
  t=magnitude((int)((x+vx*t)/256),(int)((y+vy*t)/256))/8;
 }
 if(t>85)t=85;
 int px=(int)((x+vx*t)/256),py=(int)((y+vy*t)/256);
 int angle=0;int32_t dotbest=-2147483647L;
 for(int a=0;a<64;a++){int32_t dot=(int32_t)px*dx[a]+(int32_t)py*dy[a];if(dot>dotbest){dotbest=dot;angle=a;}}
 return angle;
}
unsigned auto_fire(AutoPilot *p,const Ship *s,const Body *rocks,unsigned count,const Body *ufo,unsigned manual,const int16_t *dx,const int16_t *dy){
 if(!p->wait){p->angle=aim(s,rocks,count,ufo,dx,dy);p->wait=6;}p->wait--;
 unsigned b=manual&3; /* Human retains thrust and hyperspace. */
 if(p->angle<0)return b;
 unsigned delta=(unsigned)(p->angle+64-s->angle)&63;
 if(delta)b|=delta<=32?8:4;
 if(delta<=1||delta==63)b|=16;
 return b;
}
