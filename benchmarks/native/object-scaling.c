/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <agon/mos.h>
#include <agon/vdp.h>
#include <agon/timer.h>
#define FRAMES 200
#define PERIOD 40
#define MAX_BYTES 388
#define BID 5000
static uint8_t frames[PERIOD][MAX_BYTES];
static uint8_t shape[114];
static const uint8_t cases[][3]={{24,9,18},{25,9,18},{26,9,18},{27,9,18},{28,9,18},{29,9,18},{30,9,18},{31,9,18},{32,9,18},{32,4,18},{32,18,18},{32,9,6},{32,9,30},{24,9,6},{24,9,30}};
static uint32_t results[2][2][15][2];
static uint8_t *plot(uint8_t *p,uint8_t k,int x,int y){*p++=25;*p++=k;*p++=(uint8_t)x;*p++=(uint8_t)((uint16_t)x>>8);*p++=(uint8_t)y;*p++=(uint8_t)((uint16_t)y>>8);return p;}
static int ab(int x){return x<0?-x:x;}
static unsigned frame(uint8_t *p,int f,int n,int db){uint8_t *start=p;*p++=16;for(int j=0;j<n;j++){int x=(2*(j%8)+1)*40+ab((f+j*3)%40-20)-10;int y=(2*(j/8)+1)*60+ab((f+j*7)%40-20)-10;p=plot(p,4,x,y);*p++=23;*p++=0;*p++=0xa0;*p++=BID&255;*p++=BID>>8;*p++=1;}if(db){*p++=23;*p++=0;*p++=0xc3;}return p-start;}
static void geometry(int n,int r){int x[18],y[18];for(int i=0;i<n;i++){double a=6.283185307179586*i/n;x[i]=(int)floor(r*cos(a));y[i]=(int)floor(r*sin(a));}uint8_t *p=plot(shape,0,x[0],y[0]);for(int i=0;i<n;i++){int j=(i+1)%n;p=plot(p,1,x[j]-x[i],y[j]-y[i]);}vdp_adv_clear_buffer(BID);vdp_adv_write_block_data(BID,p-shape,(char*)shape);}
static void fence(void){vdp_flush_drawing_commands();vdp_request_pixel_colour(0,0,true);}
static void rate(uint32_t t){if(!t){printf(" n/a");return;}unsigned long q=(200000UL+t/2)/t;printf(" %lu.%lu",q/10,q%10);}
int main(void){vdp_mode(0);printf("Timer calibration: waiting 10 x 1000 ms\n");uint32_t t=getsysvar_time();for(int i=0;i<10;i++)delay(1000);printf("MOS ticks: %lu\n",(unsigned long)(getsysvar_time()-t));printf("Press a key to benchmark\n");while(!vdp_getKeyCode()){};
for(int db=0;db<2;db++){vdp_mode(1+128*db);vdp_set_pixel_coordinates();vdp_cursor_enable(false);for(int s=0;s<15;s++){int n=cases[s][0];geometry(cases[s][1],cases[s][2]);unsigned len=0;for(int f=0;f<PERIOD;f++)len=frame(frames[f],f,n,db);for(int dyn=0;dyn<2;dyn++){for(int sync=0;sync<2;sync++){fence();uint32_t start=getsysvar_time();for(int f=0;f<FRAMES;f++){uint8_t *p=frames[f%PERIOD];if(dyn){p=frames[0];frame(p,f%PERIOD,n,db);}mos_puts((const char*)p,len,0);}uint32_t submitted=getsysvar_time();if(sync)fence();results[db][dyn][s][sync]=(sync?getsysvar_time():submitted)-start;fence();}}}vdp_adv_clear_buffer(BID);}vdp_mode(0);vdp_cursor_enable(true);for(int db=0;db<2;db++){printf("DB=%d: MOS nominal FPS\n",db);printf("Obj Edg Rad Pre PreF Dyn DynF\n");for(int s=0;s<15;s++){printf("%u %u %u",(unsigned)cases[s][0],(unsigned)cases[s][1],(unsigned)cases[s][2]);for(int d=0;d<2;d++)for(int f=0;f<2;f++)rate(results[db][d][s][f]);printf("\n");}printf("Press a key\n");while(vdp_getKeyCode()){}while(!vdp_getKeyCode()){};}return 0;}
