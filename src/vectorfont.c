/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "../include/vectorfont.h"
#include <agon/vdp.h>
#include <agon/mos.h>
#include <string.h>
#define FONT_BASE 5200
/* XY on a 4 x 6 grid, top-origin. Slash lifts pen; .Y ends a centred dot at row Y. */
#define CORE_GLYPHS "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .-!?*/:^&"
static const char alphabet[]=CORE_GLYPHS ",;";
static const char *const paths[]={
"06 20 46/14 34", "06 00 30 41 42 33 03/33 44 45 36 06", "40 10 01 05 16 46", "06 00 20 42 44 26 06", "40 00 06 46/03 33", "06 00 40/03 33", "40 10 01 05 16 46 43 23", "00 06/40 46/03 43", "00 40/20 26/06 46", "40 45 36 16 05 04", "00 06/40 03 46", "00 06 46", "06 00 23 40 46", "06 00 46 40", "10 30 41 45 36 16 05 01 10", "06 00 30 41 42 33 03", "10 30 41 45 36 16 05 01 10/24 46", "06 00 30 41 42 33 03/23 46", "40 10 01 02 13 33 44 45 36 06", "00 40/20 26", "00 05 16 36 45 40", "00 26 40", "00 16 23 36 40", "00 46/40 06", "00 23 40/23 26", "00 40 06 46",
"10 30 41 45 36 16 05 01 10/05 41", "01 20 26/06 46", "01 10 30 41 42 06 46", "00 40 23 33 44 45 36 06", "30 04 44/30 36", "40 00 03 33 44 45 36 06", "40 10 01 05 16 36 45 44 33 03", "00 40 16", "10 30 41 42 33 13 04 05 16 36 45 44 33/13 02 01 10", "43 13 02 01 10 30 41 45 36 06",
"", ".6", "13 33", "20 24/.6", "01 10 30 41 42 24/.6", "21 25/02 44/42 04", "06 40",
".2/.5", "04 20 44", "46 01 10 30 41 13 04 05 16 26 44", ".5/25 16", ".2/.5/25 16"};
static const unsigned sizes[]={12,20,32,48};
static unsigned slot(unsigned size){for(unsigned i=0;i<4;i++)if(size==sizes[i])return i;return 0;}
static unsigned advance(unsigned size){return size*5/6+2;}
static uint8_t *plot(uint8_t *p,int k,int x,int y){*p++=25;*p++=k;*p++=(uint8_t)x;*p++=(uint16_t)x>>8;*p++=(uint8_t)y;*p++=(uint16_t)y>>8;return p;}
static unsigned glyph(char c){const char *q=strchr(alphabet,c);return q?(unsigned)(q-alphabet): (unsigned)(strchr(alphabet,'?')-alphabet);}
/* Append new buffers after all four original banks to keep existing VDP IDs. */
static unsigned id(unsigned s,unsigned g){
 enum { core=sizeof CORE_GLYPHS-1, extra=sizeof alphabet-1-core };
 return FONT_BASE+(g<core?s*core+g:4*core+s*extra+g-core);
}
void vectorfont_init(void){
 for(unsigned s=0;s<4;s++)for(unsigned g=0;g<sizeof alphabet-1;g++){
  const char *q=paths[g];
  if(!*q)continue;
  uint8_t data[192],*p=data;
  int size=(int)sizes[s],x=0,y=0,pen=0;
  while(*q){
   if(*q==' '){q++;continue;}
   if(*q=='/'){pen=0;q++;continue;}
   int dot=q[0]=='.';
   int nx=(dot?2:q[0]-'0')*size/6,ny=(q[1]-'0')*size/6;
   /* Relative PLOT: one pixel, or a 3x3 fill growing up from the baseline. */
   if(dot && size>=32){
    p=plot(p,0,nx-1-x,ny-2-y);
    p=plot(p,0x61,2,2);
    nx++; /* The VDP cursor is now at the bottom right. */
   }else p=plot(p,dot?0x41:pen?1:0,nx-x,ny-y);
   x=nx;y=ny;pen=1;q+=2;
  }
  vdp_adv_clear_buffer(id(s,g));
  vdp_adv_write_block_data(id(s,g),p-data,(char*)data);
 }
}
void vectorfont_shutdown(void){for(unsigned s=0;s<4;s++)for(unsigned g=0;g<sizeof alphabet-1;g++)if(*paths[g])vdp_adv_clear_buffer(id(s,g));}
unsigned vectorfont_width(unsigned size,const char *text){size=sizes[slot(size)];unsigned n=strlen(text);return n?(n-1)*advance(size)+size*4/6:0;}
uint8_t *vectorfont_append(uint8_t *p,int x,int y,unsigned size,unsigned color,const char *text){
 unsigned s=slot(size);
 /* Let the compiler fold the normal HUD advance without changing fallback sizes. */
 int step=(int)(size==12?advance(12):advance(sizes[s]));
 *p++=18;*p++=0;*p++=color;
 while(*text){char c=*text++;if(c!=' '){unsigned b=id(s,glyph(c));p=plot(p,4,x,y);*p++=23;*p++=0;*p++=0xa0;*p++=b&255;*p++=b>>8;*p++=1;}x+=step;}
 return p;
}
void vectorfont_draw(int x,int y,unsigned size,unsigned color,const char *text){uint8_t data[15];size=sizes[slot(size)];while(*text){char c[2]={*text++,0};uint8_t *p=vectorfont_append(data,x,y,size,color,c);mos_puts((const char*)data,p-data,0);x+=advance(size);}}
