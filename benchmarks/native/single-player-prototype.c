/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <agon/mos.h>
#include <agon/vdp.h>
#include <agon/joystick.h>
#include "../include/sound.h"
#define BASE 5000
#define SHIP 5010
#define ANGLES 64
static uint8_t cmd[2048], shape[80];


static uint8_t *plot(uint8_t *p,int k,int x,int y){*p++=25;*p++=k;*p++=(uint8_t)x;*p++=(uint16_t)x>>8;*p++=(uint8_t)y;*p++=(uint16_t)y>>8;return p;}
static uint8_t *colour(uint8_t *p,int c){*p++=18;*p++=0;*p++=c;return p;}
static uint8_t *object(uint8_t *p,int id,int x,int y){p=plot(p,4,x,y);*p++=23;*p++=0;*p++=0xa0;*p++=id&255;*p++=id>>8;*p++=1;return p;}
static void upload(int id,int *x,int *y,int n){uint8_t *p=plot(shape,0,x[0],y[0]);for(int i=1;i<n;i++)p=plot(p,1,x[i]-x[i-1],y[i]-y[i-1]);vdp_adv_clear_buffer(id);vdp_adv_write_block_data(id,p-shape,(char*)shape);}
static void init(void){int x[12],y[12];for(int s=0;s<3;s++)for(int variant=0;variant<3;variant++){int n=10-2*s,r=28-9*s;for(int i=0;i<n;i++){double a=6.28318530718*i/n;int rr=r-((i*(variant+1)+variant)%4)*r/8;x[i]=(int)(rr*cos(a));y[i]=(int)(rr*sin(a));}x[n]=x[0];y[n]=y[0];upload(BASE+s*3+variant,x,y,n+1);}const int sx[]={0,-8,0,8,0},sy[]={14,-10,-6,-10,14};for(int a=0;a<ANGLES;a++){double t=6.28318530718*a/ANGLES,c=cos(t),s=sin(t);for(int i=0;i<5;i++){x[i]=(int)(sx[i]*c-sy[i]*s);y[i]=(int)(sx[i]*s+sy[i]*c);}upload(SHIP+a,x,y,5);/* separate flame path */for(int i=0;i<3;i++){int fx=(i-1)*4,fy=i==1?-18:-10;x[i]=(int)(fx*c-fy*s);y[i]=(int)(fx*s+fy*c);}upload(SHIP+ANGLES+a,x,y,3);} }
static void fence(void){vdp_flush_drawing_commands();vdp_request_pixel_colour(0,0,true);}
#define Q 256L
#define W (640L*Q)
#define H (480L*Q)
#define NR 28
#define NS 4
#define NP 16
typedef struct {int32_t x,y; int16_t vx,vy; uint8_t life,kind,variant;} Body;
typedef struct {Body b; uint8_t angle,cool,thrust,shield;} Ship;
static Body rocks[NR],shots[NS],parts[NP];
static Ship ships[2];
static unsigned long score, bonus;
static unsigned lives, level;
static uint8_t over, released;
static int16_t dx[64],dy[64];
static uint16_t rng=12345;
static unsigned random16(void){rng^=(uint16_t)(rng<<7);rng^=rng>>9;rng^=(uint16_t)(rng<<8);return rng;}
static int randrange(int n){return random16()%n;}
static int16_t clamp(int v,int m){return v>m?m:v< -m?-m:v;}
static void move(Body *b){b->x+=b->vx;b->y+=b->vy;if(b->x<0)b->x+=W;if(b->x>=W)b->x-=W;if(b->y<0)b->y+=H;if(b->y>=H)b->y-=H;}
static int hit(const Body *a,const Body *b,int r){int x=(int)((a->x-b->x)/Q),y=(int)((a->y-b->y)/Q);if(x>320)x-=640;if(x< -320)x+=640;if(y>240)y-=480;if(y< -240)y+=480;if(x>r||x< -r||y>r||y< -r)return 0;return x*x+y*y<=r*r;}
static void spawn(int k,int32_t x,int32_t y){for(int i=0;i<NR;i++)if(!rocks[i].life){Body *b=&rocks[i];*b=(Body){x,y,randrange(401)-200,randrange(401)-200,1,k};b->variant=randrange(3);if(!b->vx&&!b->vy)b->vx=100;return;}}
static void burst(int32_t x,int32_t y){int n=0;for(int i=0;i<NP&&n<6;i++)if(!parts[i].life){parts[i]=(Body){x,y,randrange(1001)-500,randrange(1001)-500,20,0};n++;}}
static void respawn(int i){ships[i]=(Ship){.b={.x=320L*Q,.y=240L*Q,.life=1},.angle=0,.shield=120};}
static void wave(void){unsigned n=level>4?10:2+2*level;for(unsigned i=0;i<n;i++)spawn(0,(40L+i*57L)*Q,(i&1?420L:50L)*Q);}
static void newgame(void){for(int i=0;i<NR;i++)rocks[i].life=0;for(int i=0;i<NS;i++)shots[i].life=0;for(int i=0;i<NP;i++)parts[i].life=0;score=0;bonus=10000;lives=3;level=1;over=0;released=0;respawn(0);wave();}
static void update(uint16_t j){
 sound_tick();
 if(over){if(!joystick1_BUTTON1(j))released=1;else if(released)newgame();return;}
 Ship *s=&ships[0];Body *b=&s->b;
 s->angle=(s->angle+joystick1_RIGHT(j)-joystick1_LEFT(j))&63;
 s->thrust=joystick1_UP(j);
 if(s->thrust){b->vx=clamp(b->vx+dx[s->angle]/8,1024);b->vy=clamp(b->vy+dy[s->angle]/8,1024);}move(b);
 if(s->shield)s->shield--;if(s->cool)s->cool--;
 if(!s->cool&&joystick1_BUTTON1(j)){for(int k=0;k<NS;k++)if(!shots[k].life){shots[k]=(Body){b->x,b->y,b->vx+dx[s->angle]*8,b->vy+dy[s->angle]*8,90,0,0};move(&shots[k]);move(&shots[k]);s->cool=10;sound_shoot();break;}}
 for(int i=0;i<NR;i++)if(rocks[i].life)move(&rocks[i]);
 for(int i=0;i<NP;i++)if(parts[i].life){move(&parts[i]);parts[i].life--;}
 for(int i=0;i<NS;i++)if(shots[i].life){Body *q=&shots[i];move(q);q->life--;for(int k=0;k<NR;k++)if(rocks[k].life&&hit(q,&rocks[k],28-9*rocks[k].kind)){Body r=rocks[k];rocks[k].life=0;q->life=0;burst(r.x,r.y);sound_hit(r.kind);score+=r.kind==0?20:r.kind==1?50:100;if(score>=bonus){lives++;bonus+=10000;sound_extra_life();}if(r.kind<2){spawn(r.kind+1,r.x,r.y);spawn(r.kind+1,r.x,r.y);}break;}}
 int alive=0;for(int k=0;k<NR;k++)if(rocks[k].life){alive++;if(!s->shield&&hit(b,&rocks[k],36-9*rocks[k].kind)){burst(b->x,b->y);sound_explosion();if(--lives==0){over=1;released=0;return;}respawn(0);}}
 if(!alive){level++;wave();}
}
static unsigned render(unsigned fps10){uint8_t *p=cmd;*p++=16;p=colour(p,1);int count=0;for(int i=0;i<NR;i++)if(rocks[i].life){p=object(p,BASE+rocks[i].kind*3+rocks[i].variant,rocks[i].x/Q,rocks[i].y/Q);count++;}for(int i=0;i<1;i++){Ship *s=&ships[i];p=colour(p,2+i);if(!over&&(!s->shield||(s->shield&8))){p=object(p,SHIP+s->angle,s->b.x/Q,s->b.y/Q);if(s->thrust)p=object(p,SHIP+64+s->angle,s->b.x/Q,s->b.y/Q);}for(int k=0;k<NS;k++)if(shots[k].life&&shots[k].kind==i){p=plot(p,4,shots[k].x/Q,shots[k].y/Q);p=plot(p,1,2,1);}}p=colour(p,1);for(int i=0;i<NP;i++)if(parts[i].life){p=plot(p,4,parts[i].x/Q,parts[i].y/Q);p=plot(p,1,1,1);}/* text HUD, included in frame */char hud[80];snprintf(hud,sizeof hud,"%lu  LIVES %u  WAVE %u  FPS %u.%u  ROCK %d   ",score,lives,level,fps10/10,fps10%10,count);*p++=17;*p++=2;*p++=31;*p++=0;*p++=0;for(char *h=hud;*h;h++)*p++=*h;if(over){*p++=31;*p++=25;*p++=14;for(const char *h="GAME OVER - FIRE TO RESTART";*h;h++)*p++=*h;}*p++=23;*p++=0;*p++=0xc3;return p-cmd;}
int main(void){vdp_mode(129);vdp_set_pixel_coordinates();vdp_cursor_enable(false);vdp_define_colour(0,255,0,0,0);vdp_define_colour(1,255,170,170,170);vdp_define_colour(2,255,255,255,255);vdp_define_colour(3,255,255,0,0);init();for(int i=0;i<64;i++){double a=6.28318530718*i/64;dx[i]=(int)(-256*sin(a));dy[i]=(int)(256*cos(a));}resetJoysticks();sound_init();newgame();fence();uint32_t last=getsysvar_time(),report=last;unsigned frames=0,fps10=0;while(vdp_getKeyCode()!=27){uint32_t now=getsysvar_time(),ticks=(now-last)/2;if(!ticks)continue;last+=ticks*2;if(ticks>8)ticks=8;while(ticks--)update(getJoystickButtons());unsigned n=render(fps10);mos_puts((const char*)cmd,n,0);frames++;now=getsysvar_time();if(now-report>=120){fps10=(unsigned)((uint32_t)frames*1200/(now-report));frames=0;report=now;}}sound_shutdown();fence();for(int i=0;i<9;i++)vdp_adv_clear_buffer(BASE+i);for(int i=0;i<128;i++)vdp_adv_clear_buffer(SHIP+i);vdp_mode(0);vdp_cursor_enable(true);return 0;}
