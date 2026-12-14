/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../include/autopilot.h"
static int32_t wrap(int32_t v,int32_t span){while(v>span/2)v-=span;while(v< -span/2)v+=span;return v;}
static int magnitude(int x,int y){if(x<0)x=-x;if(y<0)y=-y;return x>y?x+y/2:y+x/2;}
static unsigned interval(const AutoPilot *p){return p->timing==AUTO_SLOW?30:p->timing==AUTO_RELAXED?20:6;}
unsigned auto_shot_delay(AutoMode mode,AutoTiming timing){return mode==AUTO_OFF?10:timing==AUTO_SLOW?30:timing==AUTO_RELAXED?15:10;}
void auto_reset(AutoPilot *p){p->timing=AUTO_FAST;p->wait=0;p->angle=-1;p->evade_wait=0;p->escape_angle=-1;p->emergency=false;p->turn_phase=false;p->turn_lock=0;p->turn_direction=0;}
void auto_set_timing(AutoPilot *p,AutoTiming timing){auto_reset(p);p->timing=timing;}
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
 if(!p->wait){p->angle=aim(s,rocks,count,ufo,dx,dy);p->wait=interval(p);}p->wait--;
 unsigned b=manual&3; /* Human retains thrust and hyperspace. */
 if(p->angle<0)return b;
 unsigned delta=(unsigned)(p->angle+64-s->angle)&63;
 if(delta)b|=delta<=32?8:4;
 if(delta<=1||delta==63)b|=16;
 return b;
}

const char *auto_name(AutoMode mode){
 switch(mode){case AUTO_EVADE:return " AUTO EVADE";case AUTO_FIRE:return " AUTO FIRE";case AUTO_FULL:return " AUTO FULL";default:return " AUTO OFF";}
}

/* Sample relative trajectories every 15 ticks, up to 90 ticks ahead.
 * Use the engine's collision radii plus a steering margin. No world mutation.
 * UFO motion, damping and future steering are approximated, not simulated. */
static void assess(const Ship *s,const Body *b,int radius,unsigned horizon,
                   int *best,int *ex,int *ey,bool *emergency){
 if(!b->life)return;
 int32_t x=wrap(b->x-s->b.x,640L*256),y=wrap(b->y-s->b.y,480L*256);
 int32_t vx=(int32_t)b->vx-s->b.vx,vy=(int32_t)b->vy-s->b.vy;
 int32_t sx=vx*15,sy=vy*15;
 /* Cheap conservative rejection using maximum relative travel. */
 int ax=(int)(x/256),ay=(int)(y/256);
 if(ax<0)ax=-ax;if(ay<0)ay=-ay;
 if(ax>radius+24+(int)((vx<0?-vx:vx)*horizon/256)||
    ay>radius+24+(int)((vy<0?-vy:vy)*horizon/256))return;
 for(unsigned t=0;t<=horizon;t+=15){
  int px=(int)(wrap(x,640L*256)/256),py=(int)(wrap(y,480L*256)/256);
  int d=magnitude(px,py),cost=d-radius+(int)t/4;
  if(d<radius+24 && cost<*best){
   *best=cost;*ex=-px;*ey=-py;
   if(!*ex&&!*ey){*ex=(int)(vx/16);*ey=(int)(vy/16);if(!*ex&&!*ey)*ex=1;}
  }
  /* Emergency only for an imminent actual overlap, not the steering margin. */
  if(t<=15 && px>=-radius && px<=radius && py>=-radius && py<=radius && px*px+py*py<=radius*radius && s->shield<=t)*emergency=true;
  x+=sx;y+=sy;
 }
}
static void evade_plan(AutoPilot *p,const Ship *s,const Body *rocks,unsigned count,
                       const Body *ufo,const Body *enemy,unsigned enemies,
                       const int16_t *dx,const int16_t *dy){
 int best=32767,ex=0,ey=0;p->escape_angle=-1;p->emergency=false;
 for(unsigned i=0;i<count;i++)assess(s,&rocks[i],36-9*rocks[i].kind,90,&best,&ex,&ey,&p->emergency);
 assess(s,ufo,ufo->kind?20:30,90,&best,&ex,&ey,&p->emergency);
 for(unsigned i=0;i<enemies;i++)if(enemy[i].life)assess(s,&enemy[i],10,enemy[i].life<90?enemy[i].life:90,&best,&ex,&ey,&p->emergency);
 if(best==32767)return;
 int32_t dotbest=-2147483647L;
 for(int a=0;a<64;a++){int32_t dot=(int32_t)ex*dx[a]+(int32_t)ey*dy[a];if(dot>dotbest){dotbest=dot;p->escape_angle=a;}}
}
static unsigned plan_control(AutoPilot *p,AutoMode mode,const Ship *s,const Body *rocks,unsigned count,const Body *ufo,const Body *enemy,unsigned enemies,unsigned manual,bool hyperspace_ready,const int16_t *dx,const int16_t *dy){
 if(mode==AUTO_OFF)return manual;
 if(mode==AUTO_FIRE)return auto_fire(p,s,rocks,count,ufo,manual,dx,dy);
 if(!p->evade_wait){evade_plan(p,s,rocks,count,ufo,enemy,enemies,dx,dy);p->evade_wait=interval(p);}p->evade_wait--;
 if(p->emergency&&hyperspace_ready&&!s->shield)return 2;
 if(p->escape_angle>=0){
  unsigned delta=(unsigned)(p->escape_angle+64-s->angle)&63;
  unsigned b=delta?(delta<=32?8:4):0;
  if(delta<=8||delta>=56)b|=1;
  return b;
 }
 /* Cruise when safe; FULL uses the unchanged FIRE planner. */
 unsigned thrust=magnitude(s->b.vx,s->b.vy)<450?1:0;
 if(mode==AUTO_FULL)return auto_fire(p,s,rocks,count,ufo,thrust,dx,dy);
 return thrust;
}

/* Relaxed steering: suppress alternate turn ticks and defer reversals.
 * Stop immediately when aligned; never force a turn past the target.
 * Emergency avoidance bypasses the limiter and clears its direction lock. */
unsigned auto_control(AutoPilot *p,AutoMode mode,const Ship *s,const Body *rocks,unsigned count,const Body *ufo,const Body *enemy,unsigned enemies,unsigned manual,bool hyperspace_ready,const int16_t *dx,const int16_t *dy){
 unsigned b=plan_control(p,mode,s,rocks,count,ufo,enemy,enemies,manual,hyperspace_ready,dx,dy);
 if(mode==AUTO_OFF||p->timing==AUTO_FAST)return b;
 if(mode!=AUTO_FIRE&&p->emergency){p->turn_lock=0;p->turn_direction=0;p->turn_phase=false;return b;}
 unsigned turn=b&12;
 if(p->turn_lock)p->turn_lock--;
 if(turn){
  if(p->turn_lock&&p->turn_direction!=turn)b&=~12u;
  else if(p->turn_direction!=turn||!p->turn_lock){p->turn_direction=turn;p->turn_lock=interval(p);}
 }
 if(p->turn_phase)b&=~12u;
 p->turn_phase++;
 if(p->turn_phase>=(p->timing==AUTO_SLOW?3u:2u))p->turn_phase=0;
 return b;
}
