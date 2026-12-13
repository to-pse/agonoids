/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <agon/mos.h>
#include <agon/vdp.h>
#define NFR 200
#define BASE 5000
#define SHIP 5010
#define ANGLES 64
static uint8_t cmd[2048], shape[80];
static const uint8_t loads[][5]={{4,4,0,8,0},{4,8,4,12,8},{4,8,16,16,16},{8,12,24,24,32}};
static uint32_t elapsed[4];
static uint8_t *plot(uint8_t *p,int k,int x,int y){*p++=25;*p++=k;*p++=(uint8_t)x;*p++=(uint16_t)x>>8;*p++=(uint8_t)y;*p++=(uint16_t)y>>8;return p;}
static uint8_t *colour(uint8_t *p,int c){*p++=18;*p++=0;*p++=c;return p;}
static uint8_t *object(uint8_t *p,int id,int x,int y){p=plot(p,4,x,y);*p++=23;*p++=0;*p++=0xa0;*p++=id&255;*p++=id>>8;*p++=1;return p;}
static void upload(int id,int *x,int *y,int n){uint8_t *p=plot(shape,0,x[0],y[0]);for(int i=1;i<n;i++)p=plot(p,1,x[i]-x[i-1],y[i]-y[i-1]);vdp_adv_clear_buffer(id);vdp_adv_write_block_data(id,p-shape,(char*)shape);}
static void init(void){int x[12],y[12];for(int s=0;s<3;s++){int n=10-2*s,r=28-9*s;for(int i=0;i<n;i++){double a=6.28318530718*i/n;int rr=r-(i%3)*r/6;x[i]=(int)(rr*cos(a));y[i]=(int)(rr*sin(a));}x[n]=x[0];y[n]=y[0];upload(BASE+s,x,y,n+1);}const int sx[]={0,-8,0,8,0},sy[]={14,-10,-6,-10,14};for(int a=0;a<ANGLES;a++){double t=6.28318530718*a/ANGLES,c=cos(t),s=sin(t);for(int i=0;i<5;i++){x[i]=(int)(sx[i]*c-sy[i]*s);y[i]=(int)(sx[i]*s+sy[i]*c);}upload(SHIP+a,x,y,5);/* separate flame path */for(int i=0;i<3;i++){int fx=(i-1)*4,fy=i==1?-18:-10;x[i]=(int)(fx*c-fy*s);y[i]=(int)(fx*s+fy*c);}upload(SHIP+ANGLES+a,x,y,3);} }
static void fence(void){vdp_flush_drawing_commands();vdp_request_pixel_colour(0,0,true);}
static unsigned build(int f,int level){uint8_t *p=cmd;*p++=16;p=colour(p,1);int j=0;for(int s=0;s<3;s++)for(int i=0;i<loads[level][s];i++,j++){int x=32+(j*97+f*(1+s))%576,y=32+(j*67+f*(2+s))%416;p=object(p,BASE+s,x,y);}for(int i=0;i<2;i++){int a=(f*(i+1)+i*32)&63,x=80+(f*(2+i)+i*230)%480,y=80+(f*(1+i)+i*130)%320;p=colour(p,2+i);p=object(p,SHIP+a,x,y);p=object(p,SHIP+ANGLES+a,x,y);}for(int i=0;i<loads[level][3];i++){if(i==0||i==loads[level][3]/2)p=colour(p,2+(i!=0));int x=4+(i*83+f*7)%632,y=4+(i*59+f*5)%472;p=plot(p,4,x,y);p=plot(p,1,3,2);}p=colour(p,1);for(int i=0;i<loads[level][4];i++){int x=4+(i*73+f*3)%632,y=4+(i*43+f*4)%472;p=plot(p,4,x,y);p=plot(p,1,1,1);}*p++=23;*p++=0;*p++=0xc3;return p-cmd;}
static void key(void){while(vdp_getKeyCode()){}while(!vdp_getKeyCode()){} }
int main(void){vdp_mode(129);vdp_set_pixel_coordinates();vdp_cursor_enable(false);printf("Clock test: start stopwatch on START.\nPress a key.\n");vdp_swap();key();printf("START\n");vdp_swap();fence();uint32_t t=getsysvar_time();while((uint32_t)(getsysvar_time()-t)<6000UL){}printf("STOP: 6000 MOS ticks\nRecord real seconds (50 or 60?).\nPress a key for FRAME LOAD.\n");vdp_swap();key();vdp_mode(129);vdp_set_pixel_coordinates();vdp_cursor_enable(false);vdp_define_colour(0,255,0,0,0);vdp_define_colour(1,255,170,170,170);vdp_define_colour(2,255,255,255,255);vdp_define_colour(3,255,255,0,0);init();unsigned bytes[4];for(int l=0;l<4;l++){fence();t=getsysvar_time();for(int f=0;f<NFR;f++){bytes[l]=build(f,l);mos_puts((const char*)cmd,bytes[l],0);}fence();elapsed[l]=getsysvar_time()-t;}for(int i=0;i<3;i++)vdp_adv_clear_buffer(BASE+i);for(int i=0;i<128;i++)vdp_adv_clear_buffer(SHIP+i);vdp_mode(0);vdp_cursor_enable(true);printf("FRAME LOAD DB 640x480 / 200 frames\nRock Shot Part Lines Bytes Ticks FPS\n");for(int l=0;l<4;l++){unsigned r=loads[l][0]+loads[l][1]+loads[l][2],lines=loads[l][0]*10+loads[l][1]*8+loads[l][2]*6+12+loads[l][3]+loads[l][4];unsigned long q=elapsed[l]?(200000UL+elapsed[l]/2)/elapsed[l]:0;printf("%u %u %u %u %u %lu %lu.%lu\n",r,(unsigned)loads[l][3],(unsigned)loads[l][4],lines,bytes[l],(unsigned long)elapsed[l],q/10,q%10);}printf("Press a key\n");key();return 0;}
