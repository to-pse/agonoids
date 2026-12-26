/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <stdint.h>
#include <stdio.h>
#include <agonvec/clock.h>
#include <agonvec/mos_input.h>
#include <agonvec/rng.h>
#include <agonvec/vdp.h>
#include "../include/options.h"
#ifdef AGONOIDS_DEVELOPMENT
#include "../include/benchmark.h"
#include <agonvec/mos_env.h>
#endif
#include "../include/hit.h"
#include "../include/version.h"
#include "../include/vectorfont.h"
#include <textformat.h>
#include "../include/geometry_tables.h"
#include <string.h>
#include "../include/highscore.h"
#include <agon/mos.h>
#include <agon/vdp.h>
#include "../include/sound.h"
#define BASE 5000
#define SHIP 5010
#define ANGLES 64
#define UFO 5140
#define HUD_SHIP 5142
_Static_assert(BASE+9<=FONT_BASE && SHIP+2*ANGLES<=FONT_BASE &&
               UFO+2<=FONT_BASE && HUD_SHIP<FONT_BASE, "Reserved glyph IDs");
#define NU 6
static uint8_t cmd[4096], shape[80];
static av_vdp transport;
enum { LIFE_COLUMNS=30 };
static struct {
 av_display display;
 uint16_t life[LIFE_COLUMNS],wave,extra,rank,name,score,initial[3];
 uint8_t caret_offset,caret_half;
} layout;

/* World positions already address the full raster. Only distances within
 * a shape or layout group are logical; round each from its own anchor. */
static bool init_layout(void){
 av_display *d=&layout.display;
 if(!av_display_init(d,resolved_config.aspect.value))return false;
 for(int i=0;i<LIFE_COLUMNS;i++)layout.life[i]=av_display_x(d,12,6+14*i);
 layout.wave=av_display_x(d,640,-220);
 layout.extra=av_display_x(d,640,-190);
 layout.rank=av_display_x(d,320,-122);
 layout.name=av_display_x(d,320,-8);
 layout.score=av_display_x(d,320,106);
 for(int i=0;i<3;i++)layout.initial[i]=av_display_x(d,320,(i-1)*60-16);
 layout.caret_half=av_display_dx(d,10);
 layout.caret_offset=av_display_dx(d,16)-layout.caret_half;
 return true;
}

/* Submission only: synchronize at setup and shutdown, never per frame. */
static bool submit(size_t n){
 return n && n<=sizeof cmd && av_vdp_send(&transport,cmd,n);
}

static uint8_t *plot(uint8_t *p,int k,int x,int y){*p++=25;*p++=k;*p++=(uint8_t)x;*p++=(uint16_t)x>>8;*p++=(uint8_t)y;*p++=(uint16_t)y>>8;return p;}
static uint8_t *colour(uint8_t *p,int c){*p++=18;*p++=0;*p++=c;return p;}
static uint8_t *object(uint8_t *p,int id,int x,int y){p=plot(p,4,x,y);*p++=23;*p++=0;*p++=0xa0;*p++=id&255;*p++=id>>8;*p++=1;return p;}
static void upload(int id,const int *x,const int *y,int n){
 int prev=0;
 uint8_t *p=shape;
 for(int i=0;i<n;i++){
  int next=av_display_dx(&layout.display,x[i]);
  p=plot(p,i!=0,next-prev,i?y[i]-y[i-1]:y[0]);
  prev=next;
 }
 vdp_adv_clear_buffer(id);
 vdp_adv_write_block_data(id,p-shape,(char*)shape);
}
static void upload_geometry(int id, const int8_t points[][2], int n)
{
    int x[12], y[12];
    for (int i=0; i<n; i++) {
        x[i]=points[i][0];
        y[i]=points[i][1];
    }
    upload(id,x,y,n);
}
static void init(void)
{
    for (int variant=0; variant<3; variant++) {
        upload_geometry(BASE+variant,rock_geometry_0[variant],11);
        upload_geometry(BASE+3+variant,rock_geometry_1[variant],9);
        upload_geometry(BASE+6+variant,rock_geometry_2[variant],7);
    }
    for (int a=0; a<ANGLES; a++) {
        upload_geometry(SHIP+a,ship_geometry[a],5);
        upload_geometry(SHIP+ANGLES+a,flame_geometry[a],3);
    }
}
static void init_hud_ship(void){int x[]={0,-4,0,4,0},y[]={-7,5,3,5,-7};upload(HUD_SHIP,x,y,5);}
static void init_ufo(void){int x[]={-22,-10,-6,6,10,22,10,-10,-22,22},y[]={0,-7,-15,-15,-7,0,7,7,0,0};upload(UFO,x,y,10);for(int i=0;i<10;i++){x[i]/=2;y[i]/=2;}upload(UFO+1,x,y,10);}
#define NR 28
#define NS 4
#define NP 16
static AutoPilot autopilot;
static bool auto_used, auto_key_down, timing_key_down, diag_key_down;
static GameOptions startup_config;
static Body rocks[NR],shots[NS],parts[NP];
static Ship ships[2];
static Body ufo, enemy[NU];
static unsigned ufo_wait,ufo_fire,ufo_turn,ufo_sound;
static unsigned ufo_audio_active;
static void ufo_audio_stop(void){if(ufo_audio_active){sound_ufo_stop();ufo_audio_active=0;}}
static void ufo_audio_tick(void){
 static const unsigned low[]={180,200,230,270,320,270,230,200};
 static const unsigned high[]={600,700,850,1000,850,700};
 if(!options.sound)return;
 if(!ufo_audio_active){sound_ufo_start(ufo.kind,ufo.kind?high[0]:low[0]);ufo_audio_active=1;ufo_sound=0;}
 else {unsigned step=ufo.kind?3:6;if(++ufo_sound>=step*(ufo.kind?6:8))ufo_sound=0;if(ufo_sound%step==0)sound_ufo_frequency(ufo.kind?high[ufo_sound/step]:low[ufo_sound/step]);}
}

static unsigned long score, bonus;
static unsigned lives, level, wave_mass;
static unsigned hyper_ticks, hyper_cool, hyper_down;
static uint8_t over, released;
static av_rng rng;
static int randrange(uint16_t n){return av_rng_bounded(&rng,n);}
static int16_t clamp(int v,int m){return v>m?m:v< -m?-m:v;}
/* Signed ADL int for the step, not for storage. Even a full int16_t
 * velocity crosses at most one seam. A negative step also fails the
 * unsigned range check. Only zero-extend after normalization. */
_Static_assert(INT_MAX >= W-1+INT16_MAX && INT_MIN <= INT16_MIN &&
               H > -(long)INT16_MIN && W > H, "check Q8 movement bounds");
_Static_assert(INT_MAX >= (639L+479L)*256 && INT_MIN < -(639L+479L)*256,
               "check UFO pixel dot product and sentinel");
static void move(Body *b){
 int x=(int)b->x+b->vx;
 if((unsigned)x>=(unsigned)W)x+=x<0?(int)W:-(int)W;
 b->x=(unsigned)x;
 int y=(int)b->y+b->vy;
 if((unsigned)y>=(unsigned)H)y+=y<0?(int)H:-(int)H;
 b->y=(unsigned)y;
}
#if defined(AGONOIDS_HIT_REF)
#define HIT_NAME "REF"
#define HIT_KERNEL "REF"
static int hit(const Body *a,const Body *b,int r){int x=(int)((a->x-b->x)/Q),y=(int)((a->y-b->y)/Q);if(x>320)x-=640;if(x< -320)x+=640;if(y>240)y-=480;if(y< -240)y+=480;if(x>r||x< -r||y>r||y< -r)return 0;return x*x+y*y<=r*r;}
#elif defined(AGONOIDS_HIT_COMBO) || !defined(AGONDEV)
#define HIT_NAME "COMBO"
#define HIT_KERNEL "COMBO"
#define hit hit_combined
#else
#define HIT_NAME "ADL N24 RENDER"
#define HIT_KERNEL "ADL"
#define hit hit_adl
#endif
static void spawn(int k,int32_t x,int32_t y){for(int i=0;i<NR;i++)if(!rocks[i].life){Body *b=&rocks[i];*b=(Body){x,y,randrange(401)-200,randrange(401)-200,1,k};b->variant=randrange(3);if(!b->vx&&!b->vy)b->vx=100;return;}}
static void burst(int32_t x,int32_t y){int n=0;for(int i=0;i<NP&&n<6;i++)if(!parts[i].life){parts[i]=(Body){x,y,randrange(1001)-500,randrange(1001)-500,20,0};n++;}}
static void respawn(int i){auto_set_timing(&autopilot,options.auto_timing);if(options.sound)sound_thrust_stop(i);hyper_ticks=hyper_cool=0;ships[i]=(Ship){.b={.x=320L*Q,.y=240L*Q,.life=1},.angle=0,.shield=120};}
static void wave(void){unsigned n=level>4?10:2+2*level;wave_mass=n*4;for(unsigned i=0;i<n;i++)spawn(0,(40+(int)i*57)*(int)Q,(i&1?420L:50L)*Q);}
static void newgame(void){auto_used=options.auto_mode!=AUTO_OFF;ufo_audio_stop();if(options.sound)sound_pulse_stop();for(int i=0;i<NR;i++)rocks[i].life=0;for(int i=0;i<NS;i++)shots[i].life=0;for(int i=0;i<NP;i++)parts[i].life=0;memset(&ufo,0,sizeof ufo);memset(enemy,0,sizeof enemy);ufo_wait=900;score=0;bonus=10000;lives=options.lives;level=options.start_wave;if(options.seed_set)av_rng_seed(&rng,options.seed);over=0;released=0;hyper_down=0;respawn(0);wave();}
/* Q8 velocity, rounded toward zero; minimum decay avoids residual drift. */
static int16_t damp(int16_t v){int m=v<0?-v:v;int d=(m+127)/200;if(!d&&m)d=1;return v<0?-(m-d):m-d;}
static void award(unsigned points){score+=points;if(score>=bonus){lives++;bonus+=10000;if(options.sound)sound_extra_life();}}
/* Shared destruction path; only player shots earn points. */
static void kill_rock(int k,int credit){Body r=rocks[k];rocks[k].life=0;burst(r.x,r.y);if(options.sound)sound_hit(r.kind);if(credit)award(r.kind==0?20:r.kind==1?50:100);if(r.kind<2){spawn(r.kind+1,r.x,r.y);spawn(r.kind+1,r.x,r.y);}}
static void kill_ufo(void){ufo_audio_stop();burst(ufo.x,ufo.y);ufo.life=0;ufo_wait=360+randrange(360);if(options.sound)sound_hit(0);}
static void update_ufo(Ship *s){
 if(!options.ufo)return;
 if(!ufo.life){if(ufo_wait)ufo_wait--;else{int small=randrange(100)<(level>=8?80:level*10);int dir=randrange(2)?1:-1;ufo=(Body){dir>0?0:W-1,(40L+randrange(400))*Q,dir*(small?448+64*(level>11?10:level-1):256+32*(level>11?10:level-1)),0,1,small,0};ufo_fire=60;ufo_turn=30;ufo_sound=0;}}
 if(ufo.life){
 int ux=(int)ufo.x+ufo.vx,uy=(int)ufo.y+ufo.vy;
 if(uy<20*(int)Q){uy=20*(int)Q;ufo.vy=-ufo.vy;}
 if(uy>(int)H-20*(int)Q){uy=(int)H-20*(int)Q;ufo.vy=-ufo.vy;}
 ufo.x=ux;ufo.y=uy; /* Preserve the signed exit position even when inactive. */
 if(ux<0||ux>=(int)W){ufo_audio_stop();ufo.life=0;ufo_wait=360+randrange(360);}else{
 if(!--ufo_turn){ufo.vy=(randrange(3)-1)*(ufo.kind?384:256);ufo_turn=30+randrange(60);}
 ufo_audio_tick();
 if(!--ufo_fire){int a=randrange(64);if(ufo.kind){
  /* Divide the signed differences before multiplying; truncate toward zero. */
  int x=((int)s->b.x-(int)ufo.x)/(int)Q,y=((int)s->b.y-(int)ufo.y)/(int)Q;
  int best=INT_MIN;
  for(int k=0;k<64;k++){int dot=x*dx[k]+y*dy[k];if(dot>best){best=dot;a=k;}}
  int spread=level<=3?8:level<=6?6:level<=9?4:3;a=(a+64+randrange(2*spread+1)-spread)&63;}for(int i=0;i<NU;i++)if(!enemy[i].life){enemy[i]=(Body){ufo.x,ufo.y,dx[a]*5,dy[a]*5,100,0,0};if(options.sound)sound_ufo_shoot();break;}ufo_fire=ufo.kind?48+randrange(43):90+randrange(61);}
 for(int i=0;i<NS;i++)if(shots[i].life&&hit(&shots[i],&ufo,HIT_SHOT_UFO(ufo.kind))){shots[i].life=0;award(ufo.kind?1000:200);kill_ufo();break;}
 }}
 /* UFO hull and enemy projectiles collide with rocks, without score credit. */
 if(ufo.life)for(int k=0;k<NR;k++)if(rocks[k].life&&hit(&ufo,&rocks[k],HIT_UFO_ROCK(rocks[k].kind,ufo.kind))){kill_ufo();kill_rock(k,0);break;}
 for(int i=0;i<NU;i++)if(enemy[i].life){Body *q=&enemy[i];move(q);q->life--;if(q->life)for(int k=0;k<NR;k++)if(rocks[k].life&&hit(q,&rocks[k],HIT_ROCK(rocks[k].kind))){q->life=0;kill_rock(k,0);break;}}
}
static void update(unsigned bmask){
 if(options.sound)sound_tick();
 if(over)return;
 Ship *s=&ships[0];Body *b=&s->b;
 unsigned down=(bmask&2)!=0;
 if(hyper_cool)hyper_cool--;
 if(options.hyperspace&&down&&!hyper_down&&!hyper_cool&&!hyper_ticks){burst(b->x,b->y);hyper_ticks=15;hyper_cool=180;b->vx=b->vy=0;s->thrust=0;if(options.sound)sound_hyperspace();}
 hyper_down=down;
 if(hyper_ticks){if(!--hyper_ticks){auto_set_timing(&autopilot,options.auto_timing);b->x=randrange(640)*(int)Q;b->y=randrange(480)*(int)Q;s->shield=0;burst(b->x,b->y);}}else{
 s->angle=(s->angle+((bmask&8)!=0)-((bmask&4)!=0))&63;
 s->thrust=(bmask&1)!=0;
 if(s->thrust){b->vx=clamp(b->vx+dx[s->angle]/8,1024);b->vy=clamp(b->vy+dy[s->angle]/8,1024);}else if(options.damping){b->vx=damp(b->vx);b->vy=damp(b->vy);}move(b);
 if(s->shield)s->shield--;if(s->cool)s->cool--;
 if(!s->cool&&(bmask&16)){for(int k=0;k<NS;k++)if(!shots[k].life){shots[k]=(Body){b->x,b->y,b->vx+dx[s->angle]*8,b->vy+dy[s->angle]*8,90,0,0};move(&shots[k]);move(&shots[k]);s->cool=auto_shot_delay(options.auto_mode,options.auto_timing);if(options.sound)sound_shoot();break;}}
 }
 for(int i=0;i<NR;i++)if(rocks[i].life)move(&rocks[i]);
 for(int i=0;i<NP;i++)if(parts[i].life){move(&parts[i]);parts[i].life--;}
 for(int i=0;i<NS;i++)if(shots[i].life){Body *q=&shots[i];move(q);q->life--;for(int k=0;k<NR;k++)if(rocks[k].life&&hit(q,&rocks[k],HIT_ROCK(rocks[k].kind))){q->life=0;kill_rock(k,1);break;}}
 update_ufo(s);
 if(!hyper_ticks&&!s->shield){int collision=ufo.life&&hit(b,&ufo,HIT_SHIP_UFO(ufo.kind));if(collision)kill_ufo();for(int i=0;i<NU;i++)if(enemy[i].life&&hit(b,&enemy[i],HIT_SHIP_ENEMY)){enemy[i].life=0;collision=1;}if(collision){burst(b->x,b->y);if(options.sound)sound_explosion();if(--lives==0){over=1;return;}respawn(0);}}
 int alive=0;unsigned mass=0;for(int k=0;k<NR;k++)if(rocks[k].life){alive++;mass+=4u>>rocks[k].kind;if(!hyper_ticks&&!s->shield&&hit(b,&rocks[k],HIT_SHIP_ROCK(rocks[k].kind))){burst(b->x,b->y);if(options.sound)sound_explosion();if(--lives==0){over=1;released=0;return;}respawn(0);}}
 if(!alive){level++;wave();mass=wave_mass;}
 if(options.sound)sound_pulse_tick(mass,wave_mass,alive==1);
}
/* Diagnostic snapshot: cached raster text, sampled once per reporting interval.
 * VDU 5 draws bitmap glyphs at graphics cursor; VDU 4 restores text mode. */
static char diag_text[96];
static unsigned diag_min=0,diag_peak_bytes=0;
static bool diag_reset_pending;
static void diag_reset(void){diag_min=diag_peak_bytes=0;diag_text[0]=0;diag_reset_pending=true;}
static void diag_report(unsigned fps10){
 unsigned a=0,b=0,c=0,d=0;
 for(int i=0;i<NR;i++)a+=!!rocks[i].life;
 for(int i=0;i<NS;i++)b+=!!shots[i].life;
 for(int i=0;i<NP;i++)c+=!!parts[i].life;
 for(int i=0;i<NU;i++)d+=!!enemy[i].life;
 if(!diag_min||fps10<diag_min)diag_min=fps10;
 {TextFormat tf; text_begin(&tf,diag_text,sizeof diag_text);text_add(&tf,"FPS ");text_uint(&tf,(unsigned long)(fps10/10),0,' ');text_add(&tf,".");text_uint(&tf,(unsigned long)(fps10%10),0,' ');text_add(&tf," MIN ");text_uint(&tf,(unsigned long)(diag_min/10),0,' ');text_add(&tf,".");text_uint(&tf,(unsigned long)(diag_min%10),0,' ');text_add(&tf," A");text_uint(&tf,(unsigned long)(a),0,' ');text_add(&tf," S");text_uint(&tf,(unsigned long)(b),0,' ');text_add(&tf," P");text_uint(&tf,(unsigned long)(c),0,' ');text_add(&tf," U");text_uint(&tf,(unsigned long)((unsigned)!!ufo.life),0,' ');text_add(&tf," E");text_uint(&tf,(unsigned long)(d),0,' ');text_add(&tf," TXMAX ");text_uint(&tf,(unsigned long)(diag_peak_bytes),0,' ');text_add(&tf,auto_name(options.auto_mode));text_add(&tf,options.auto_timing==AUTO_SLOW?"/SLOW":options.auto_timing==AUTO_RELAXED?"/RELAXED":"/FAST");}
 diag_peak_bytes=0;
}
/* Q8 -> pixels, including negative fractions. On little-endian ADL the
 * upper three bytes are floor(q/256); memcpy avoids aliasing/alignment
 * assumptions. Correct toward zero without negating INT32_MIN. */
static inline int render_pixel(const int32_t *q){
#ifdef AGONDEV
 _Static_assert(Q==256 && sizeof(int32_t)==4 && sizeof(int)==3 &&
                INT_MIN==(-8388607-1) && __BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__,
                "Q8 conversion requires little-endian two's complement ADL");
 const unsigned char *p=(const unsigned char *)q;
 int pixel;
 __builtin_memcpy(&pixel,p+1,sizeof pixel);
 if(pixel<0 && p[0])++pixel;
 return pixel;
#else
 return *q/Q;
#endif
}
/* As in the Development build, keep the HUD temporaries out of the
 * simulation's stack frame on ADL (short indexed displacements). */
static __attribute__((noinline)) unsigned render(void){
 uint8_t *p=cmd;*p++=16;p=colour(p,1);
 for(int i=0;i<NR;i++)if(rocks[i].life){
  /* Three variants per kind (0..2): row offset is at most six. */
  p=object(p,BASE+(uint8_t)(rocks[i].kind*3)+rocks[i].variant,
           render_pixel(&rocks[i].x),render_pixel(&rocks[i].y));
 }
 for(int i=0;i<1;i++){
  Ship *s=&ships[i];p=colour(p,2+i);
  if(!over&&!hyper_ticks&&(!s->shield||(s->shield&8))){
   int x=render_pixel(&s->b.x),y=render_pixel(&s->b.y);
   p=object(p,SHIP+s->angle,x,y);
   if(s->thrust)p=object(p,SHIP+64+s->angle,x,y);
  }
  /* Local dx 1 (particles) and 2 (both shot types) round to 1 and 2
   * in both profiles. Keep these short strokes inline. */
  for(int k=0;k<NS;k++)if(shots[k].life&&shots[k].kind==i){
   p=plot(p,4,render_pixel(&shots[k].x),render_pixel(&shots[k].y));p=plot(p,1,2,1);
  }
 }
 p=colour(p,1);
 for(int i=0;i<NP;i++)if(parts[i].life){
  p=plot(p,4,render_pixel(&parts[i].x),render_pixel(&parts[i].y));p=plot(p,1,1,1);
 }
 p=colour(p,3);
 if(ufo.life)p=object(p,UFO+ufo.kind,render_pixel(&ufo.x),render_pixel(&ufo.y));
 for(int i=0;i<NU;i++)if(enemy[i].life){
  p=plot(p,4,render_pixel(&enemy[i].x),render_pixel(&enemy[i].y));p=plot(p,1,2,1);
 }
 /* Vector HUD: compact, fixed positions, no bitmap text. */
 char hud[80]; {TextFormat tf; text_begin(&tf,hud,sizeof hud);text_uint(&tf,(unsigned long)(score),6,'0');}p=vectorfont_append(p,12,8,12,2,hud);
 /* lives includes the active ship; display only reserves. */
 unsigned reserves=lives?lives-1:0;unsigned icons=reserves>99?99:reserves;
 p=colour(p,2);
 int col=0,y=30;
 for(unsigned i=0;i<icons;i++){
  p=object(p,HUD_SHIP,layout.life[col++],y);
  if(col==LIFE_COLUMNS){col=0;y+=16;}
 }
 if(reserves>99){{TextFormat tf; text_begin(&tf,hud,sizeof hud);text_add(&tf,"EXTRA ");text_uint(&tf,(unsigned long)(reserves-99),0,' ');}p=vectorfont_append(p,layout.extra,30,12,2,hud);}
 {TextFormat tf; text_begin(&tf,hud,sizeof hud);text_add(&tf,"WAVE ");text_uint(&tf,(unsigned long)(level),0,' ');}p=vectorfont_append(p,layout.wave,8,12,2,hud);

 if(over)p=vectorfont_append(p,(640-(int)vectorfont_width(32,"GAME OVER"))/2,220,32,3,"GAME OVER");
 if(options.diagnostics){unsigned bytes=p-cmd+3;if(bytes>diag_peak_bytes)diag_peak_bytes=bytes;
  p=colour(p,1);*p++=5;p=plot(p,4,8,464);size_t len=strlen(diag_text);memcpy(p,diag_text,len);p+=len;*p++=4;
 }
 *p++=23;*p++=0;*p++=0xc3;return p-cmd;}
/* Arcade state machine; input sampled on the same VBLANK tick as gameplay. */
enum { TITLE, SCORES, PLAY, GAMEOVER, INITIALS, DEMO };
/* AGONZONE uses 1200/3600 MOS ticks. Our simulation runs at half that rate. */
enum { SIM_HZ=60, TITLE_STEPS=10*SIM_HZ, SCORES_STEPS=10*SIM_HZ,
       DEMO_STEPS=30*SIM_HZ, BLINK_STEPS=SIM_HZ/2, DEMO_SEED=123 };
static int screen=TITLE, position, save_failed;
static int highlight_rank=-1;
static unsigned age, repeat_age, initials_idle;
#define TITLE_ROCKS 5
static Body title_rocks[TITLE_ROCKS];
/* Independent PRNG: attract mode must not consume gameplay random numbers. */
static av_rng title_rng;
static void title_init(void){
 /* Only the all-zero state is outside the seeded cycle. */
 if(!title_rng.x&&!title_rng.y){
  uint16_t seed=(uint16_t)getsysvar_time();
  av_rng_seed(&title_rng,seed?seed:12345);
 }
 for(int i=0;i<TITLE_ROCKS;i++){
  unsigned a=av_rng_bounded(&title_rng,64);int speed=40+av_rng_bounded(&title_rng,81);
  int32_t x=(int32_t)av_rng_bounded(&title_rng,640)*Q;
  int32_t y=(int32_t)av_rng_bounded(&title_rng,480)*Q;
  title_rocks[i]=(Body){x,y,(int16_t)((int32_t)dx[a]*speed/256),(int16_t)((int32_t)dy[a]*speed/256),1,0,0};
 }
}
#define INITIALS_TIMEOUT (15u * 60u)
static char initials[4]="AAA";
static const char initials_charset[]=AV_SCORES_ALPHABET;
static const unsigned initials_charset_count=sizeof initials_charset-1;
static unsigned previous, repeat_dir;
static unsigned active_port=AV_JOY_1, previous_fire;
static uint8_t held_start;
/* Keep the three start edges independent, even when another fire is held. */
enum { START_JOY1=1, START_JOY2=2, START_SPACE=4 };
static unsigned start_buttons(const av_input_sample *s){
 return ((s->joy1&AV_INPUT_FIRE1)?START_JOY1:0)|((s->joy2&AV_INPUT_FIRE1)?START_JOY2:0)|((s->keys&AV_INPUT_FIRE1)?START_SPACE:0);
}
static unsigned game_buttons(const av_input_sample *s){
 uint8_t joy=active_port==AV_JOY_1?s->joy1:s->joy2;
 if(screen==PLAY){
  if(!options.hyperspace_down)joy&=~AV_INPUT_DOWN;
  if(joy&AV_INPUT_FIRE2)joy|=AV_INPUT_DOWN;
 }
 return (joy|s->keys)&(AV_INPUT_DIRECTIONS|AV_INPUT_FIRE1);
}
static void enter(int state){if(screen==SCORES&&state!=SCORES)highlight_rank=-1;if(state!=PLAY){ufo_audio_stop();if(options.sound){sound_thrust_stop(0);sound_pulse_stop();}}if(state==PLAY)diag_reset();if(state==TITLE)title_init();screen=state;age=0;repeat_age=0;repeat_dir=0;}
static void start_game(bool restore){if(restore)options=startup_config;newgame();save_failed=0;enter(PLAY);}
/* Borrow the playfield and the active RNG slot, not the player's stream.
 * The saved RNG may still be (0,0) before the first manual start. */
static av_rng saved_rng;
static GameOptions saved_options;
/* newgame resets live objects, but normally retains inactive slot bytes. */
static void clear_demo_slots(void){
 memset(rocks,0,sizeof rocks);
 memset(shots,0,sizeof shots);
 memset(parts,0,sizeof parts);
 ufo_fire=ufo_turn=ufo_sound=0;
}
static void start_demo(void){
 saved_rng=rng;
 saved_options=options;
 options=(GameOptions){.damping=true,.ufo=true,.hyperspace=true,.start_wave=1,.lives=3,
                       .seed_set=true,.seed=DEMO_SEED,.auto_mode=AUTO_FULL,.auto_timing=AUTO_FAST};
 clear_demo_slots();
 newgame();
 enter(DEMO);
}
static void leave_demo(void){
 rng=saved_rng;
 options=saved_options;
 clear_demo_slots();
}
static void play_tick(unsigned b){
 if(options.auto_mode!=AUTO_OFF){
  auto_used=true;
  if(!hyper_ticks)b=auto_control(&autopilot,options.auto_mode,&ships[0],rocks,NR,&ufo,enemy,NU,b,options.hyperspace&&hyper_cool<=1&&!hyper_down,dx,dy);
  else b=0;
 }
 update(b);
 if(options.sound){if(over||hyper_ticks)sound_thrust_stop(0);else sound_thrust(0,ships[0].thrust);}
 if(over&&screen!=DEMO)enter(GAMEOVER);
}
static void arcade_tick(const volatile uint8_t *map,const uint32_t *poll_time){
 av_input_sample sample;
 av_mos_input_read(&sample,map);
 unsigned fire=start_buttons(&sample),fire_edge=fire&~previous_fire;previous_fire=fire;
 bool attract=screen==TITLE||screen==SCORES||screen==DEMO;
 if(attract&&(fire_edge&(START_JOY1|START_JOY2)))active_port=(fire_edge&START_JOY1)?AV_JOY_1:AV_JOY_2;
 unsigned b=game_buttons(&sample),edge=b&~previous;previous=b;age++;
 /* BBC INKEY A = -66: bitmap index 65, byte 8, bit 1. */
 bool a_down=(map[8]&2)!=0;
 if(screen==PLAY&&a_down&&!auto_key_down){options.auto_mode=(AutoMode)((options.auto_mode+1)%4);if(options.auto_mode!=AUTO_OFF)auto_used=true;auto_set_timing(&autopilot,options.auto_timing);}
 auto_key_down=a_down;
 /* BBC INKEY T = -36: bitmap index 35, byte 4, bit 3. */
 bool t_down=(map[4]&8)!=0;
 if(screen==PLAY&&t_down&&!timing_key_down){options.auto_timing=(AutoTiming)((options.auto_timing+1)%3);auto_set_timing(&autopilot,options.auto_timing);}
 timing_key_down=t_down;
 /* BBC INKEY D = -51: bitmap index 50, byte 6, bit 2. */
 bool d_down=(map[6]&4)!=0;
 if(d_down&&!diag_key_down&&screen!=DEMO){options.diagnostics=!options.diagnostics;diag_reset();}
 diag_key_down=d_down;
 if(screen==PLAY){
  if(held_start){
   unsigned sources=START_SPACE|(active_port==AV_JOY_1?START_JOY1:START_JOY2);
   if(!(av_input_gate(&held_start,fire)&sources))b&=~AV_INPUT_FIRE1;
  }
  play_tick(b);
  return;
 }
 if(options.sound)sound_tick();
 if(screen==TITLE)for(int i=0;i<TITLE_ROCKS;i++)move(&title_rocks[i]);
 if(attract){
  if(fire_edge){
   if(screen==DEMO)leave_demo();
   held_start=fire;
   /* Only the first manual start sees the all-zero gameplay state. */
   if(!options.seed_set&&!rng.x&&!rng.y)
    av_rng_seed(&rng,(uint16_t)*poll_time^(uint16_t)(*poll_time>>16));
   start_game(false);
  }else if(screen==DEMO){
   play_tick(0);
   if(over||age>=DEMO_STEPS){
    enter(TITLE);
    leave_demo();
   }
  }else if(screen==TITLE&&age>=TITLE_STEPS)enter(SCORES);
  else if(screen==SCORES&&age>=SCORES_STEPS)start_demo();
  return;
 }
 if(screen==GAMEOVER){if(age>=120){if(startup_config.auto_mode!=AUTO_OFF){start_game(true);return;}if(options.highscore&&!auto_used&&av_scores_rank(&highscores,score)>=0){position=0;memcpy(initials,"AAA",4);initials_idle=0;enter(INITIALS);}else enter(SCORES);}return;}
 unsigned dir=b&15;if(dir!=repeat_dir){repeat_dir=dir;repeat_age=0;}else if(dir){repeat_age++;if(repeat_age>=18&&(repeat_age-18)%5==0)edge|=dir;}
 if(edge&31)initials_idle=0;else initials_idle++;
 if(edge&4)position=(position+2)%3;if(edge&8)position=(position+1)%3;
 if(edge&3){const char *c=strchr(initials_charset,initials[position]);int k=c?(int)(c-initials_charset):0;k=(k+((edge&1)?1:initials_charset_count-1))%initials_charset_count;initials[position]=initials_charset[k];}
 if((edge&16)&&position<2)position++;
 else if((edge&16)||initials_idle>=INITIALS_TIMEOUT){
  save_failed=!hs_insert(initials,score,&highlight_rank);
  enter(SCORES);
 }
}
static uint8_t *center(uint8_t *p,int y,unsigned size,unsigned color,const char *s){return vectorfont_append(p,(640-(int)vectorfont_width(size,s))/2,y,size,color,s);}
static uint8_t *start_prompt(uint8_t *p){
 if(screen!=SCORES&&(age/BLINK_STEPS)%2)return p;
 return center(p,screen==TITLE?285:398,20,2,"FIRE OR SPACE TO START");
}
static uint8_t *column(uint8_t *p,int x,int y,unsigned color,const char *s){return vectorfont_append(p,x-(int)vectorfont_width(12,s)/2,y,12,color,s);}
/* Keep menu layout temporaries out of the inlined Release play loop. */
static __attribute__((noinline)) unsigned menu_render(void){uint8_t *p=cmd;char line[80];*p++=16;
 if(screen==DEMO){
  unsigned n=render();
  /* Insert the prompt before the single, final three-byte swap. */
  p=start_prompt(cmd+n-3);
 }else if(screen==TITLE){p=colour(p,1);for(int i=0;i<TITLE_ROCKS;i++)p=object(p,BASE+i%9,title_rocks[i].x/Q,title_rocks[i].y/Q);
 p=center(p,32,48,3,"AGONOIDS");p=center(p,105,20,1,"AN ARCADE SPACE GAME");p=colour(p,2);p=object(p,SHIP,320,240);
  p=start_prompt(p);
  {TextFormat tf; text_begin(&tf,line,sizeof line);text_add(&tf,"HIGH SCORE ");text_uint(&tf,highscores.count?highscores.entries[0].score:0,6,'0');}p=center(p,350,20,3,line);p=center(p,428,12,1,"TOBIAS ERICHSEN & LLM - 2026");
 p=vectorfont_append(p,640-12-(int)vectorfont_width(12,AGONOIDS_VERSION),456,12,1,AGONOIDS_VERSION);
 }else if(screen==SCORES){p=center(p,18,32,3,"HIGH SCORES");const int rank_x=layout.rank,name_x=layout.name,score_x=layout.score;
 p=column(p,rank_x,65,1,"RANK");p=column(p,name_x,65,1,"NAME");p=column(p,score_x,65,1,"SCORE");
 for(int i=0;i<HS_COUNT;i++){
  const av_score_entry *entry=av_scores_at(&highscores,i);
  int y=92+i*28;unsigned row_color=i==highlight_rank?3:2;
  TextFormat tf; text_begin(&tf,line,sizeof line);text_uint(&tf,(unsigned long)(i+1),0,' ');
  p=column(p,rank_x,y,row_color,line);
  if(entry){memcpy(line,entry->initials,3);line[3]=0;}
  p=column(p,name_x,y,row_color,entry?line:"---");
  if(entry){text_begin(&tf,line,sizeof line);text_uint(&tf,entry->score,6,'0');}
  else strcpy(line,"------");
  p=column(p,score_x,y,row_color,line);
 }
 p=start_prompt(p);if(save_failed)p=center(p,448,12,3,"SD SAVE FAILED - SCORE IN MEMORY ONLY");
 }else if(screen==INITIALS){p=center(p,25,32,3,"NEW HIGH SCORE!");{TextFormat tf; text_begin(&tf,line,sizeof line);text_uint(&tf,(unsigned long)(score),6,'0');text_add(&tf," POINTS");}p=center(p,85,20,2,line);p=center(p,135,20,1,"ENTER YOUR INITIALS");
 for(int i=0;i<3;i++){
  line[0]=initials[i];line[1]=0;
  int x=layout.initial[i];
  p=vectorfont_append(p,x,205,48,i==position?3:2,line);
  if(i==position){
   p=colour(p,3);p=plot(p,4,x+layout.caret_offset,270);
   p=plot(p,1,layout.caret_half,-10);p=plot(p,1,layout.caret_half,10);
  }
 }
 p=center(p,320,12,1,"UP/DOWN: LETTER  LEFT/RIGHT: POSITION");p=center(p,365,20,2,"FIRE / SPACE: NEXT / SAVE");{TextFormat tf; text_begin(&tf,line,sizeof line);text_add(&tf,"AUTO SAVE IN ");text_uint(&tf,(unsigned long)((INITIALS_TIMEOUT-initials_idle+59)/60),2,' ');text_add(&tf," SEC");}p=center(p,425,12,1,line);}
 *p++=23;*p++=0;*p++=0xc3;return p-cmd;}

/* Keep the full sample for gap detection and the first manual start.
 * The clock owns step grouping, phase and the catch-up limit. */
typedef struct { av_clock sim; uint32_t previous; } GameClock;

static uint32_t start_clock(GameClock *clock){
 uint32_t now=getsysvar_time();
 clock->previous=now;
 av_clock_init(&clock->sim,(av_tick)now,2,8);
 return now;
}

static uint8_t due_steps(GameClock *clock){
 uint32_t now=getsysvar_time(),gap=now-clock->previous;
 clock->previous=now;
 if(gap>AV_TICK_MAX){
  av_clock_reset(&clock->sim,(av_tick)now);
  return 0;
 }
 return av_clock_advance(&clock->sim,(av_tick)now);
}

#ifdef AGONOIDS_DEVELOPMENT
/* Benchmark 01: FNV-1a of the 915-byte v2 little-endian state.
 * Explicit widths, including signed values modulo 2^(8*n); no struct bytes. */
static uint32_t hash_value(uint32_t hash,uint32_t value,unsigned n){
 for(unsigned i=0;i<n;++i){
  hash=(hash^(uint8_t)value)*16777619UL;
  value>>=8;
 }
 return hash;
}
#define HASH(x,n) hash=hash_value(hash,(x),(n))
static uint32_t hash_bodies(uint32_t hash,const Body *b,unsigned count){
 for(unsigned i=0;i<count;++i){
  HASH(b[i].x,4);HASH(b[i].y,4);HASH(b[i].vx,2);HASH(b[i].vy,2);
  HASH(b[i].life,1);HASH(b[i].kind,1);HASH(b[i].variant,1);
 }
 return hash;
}
static uint32_t state_hash(const Benchmark *b){
 uint32_t hash=2166136261UL;
 HASH(b->run.completed,3);HASH(b->game_overs,3);HASH(rng.x,2);HASH(rng.y,2);
 HASH(score,4);HASH(bonus,4);
 HASH(lives,3);HASH(level,3);HASH(wave_mass,3);HASH(over,1);
 HASH(hyper_ticks,3);HASH(hyper_cool,3);HASH(hyper_down,3);
 hash=hash_bodies(hash,&ships[0].b,1);
 HASH(ships[0].angle,1);HASH(ships[0].cool,1);HASH(ships[0].thrust,1);HASH(ships[0].shield,1);
 hash=hash_bodies(hash,rocks,NR);hash=hash_bodies(hash,shots,NS);
 hash=hash_bodies(hash,parts,NP);hash=hash_bodies(hash,&ufo,1);hash=hash_bodies(hash,enemy,NU);
 HASH(ufo_wait,3);HASH(ufo_fire,3);HASH(ufo_turn,3);
 HASH(autopilot.timing,3);HASH(autopilot.wait,3);HASH(autopilot.angle,3);
 HASH(autopilot.evade_wait,3);HASH(autopilot.escape_angle,3);HASH(autopilot.emergency,1);
 HASH(autopilot.turn_phase,3);HASH(autopilot.turn_lock,3);HASH(autopilot.turn_direction,3);
#undef HASH
 return hash;
}

/* A cancelled run succeeds without a page. An output failure invalidates
 * even the final packet, independently of the first terminal run status. */
static size_t run_benchmark(Benchmark *b){
 *b=(Benchmark){0};
 if(!av_benchmark_run_init(&b->run,&benchmark_config)){b->status=BENCH_SETUP;return 0;}
 start_game(true);
 if(!av_vdp_pixel(&transport,true))return 0;
 GameClock clock;
 b->start=b->last=b->window_start=start_clock(&clock);
 while(av_benchmark_can_step(&b->run)){
  if(vdp_getKeyCode()==27){av_benchmark_abort(&b->run);break;}
  uint8_t steps=due_steps(&clock);
  if(!steps)continue;
  for(;steps&&av_benchmark_can_step(&b->run);--steps){
   if(over)start_game(true); /* no menu or idle ticks between rounds */
   play_tick(0);
   if(options.sound&&!sound_flush())return 0;
   if(over)++b->game_overs;
   av_benchmark_step_done(&b->run);
  }
  unsigned n=render();
  if(!submit(n)){av_benchmark_fail(&b->run);b->status=BENCH_PACKET;return 0;}
  benchmark_frame(b,getsysvar_time());
 }
 if(b->run.status==AV_BENCHMARK_ABORTED){b->status=BENCH_USER;return 0;}
 if(b->run.status!=AV_BENCHMARK_COMPLETE){b->status=BENCH_SETUP;return 0;}
 b->hash=state_hash(b);
 size_t report=benchmark_report(b,HIT_NAME,b->hash,cmd,sizeof cmd);
 if(!report)b->status=BENCH_RESULT_TEXT;
 return report;
}
#endif

static void run_interactive(void){
 const volatile uint8_t *map=av_mos_input_init();
 hs_load();
 av_input_sample initial;
 av_mos_input_read(&initial,map);
 previous=game_buttons(&initial);previous_fire=start_buttons(&initial);
 auto_key_down=(map[8]&2)!=0;timing_key_down=(map[4]&8)!=0;diag_key_down=(map[6]&4)!=0;
 if(startup_config.auto_mode!=AUTO_OFF){
  /* Direct autostart has no input edge. Keep its continuous default stream. */
  if(!options.seed_set)av_rng_seed(&rng,12345);
  start_game(true);
 }else enter(TITLE);
 if(!av_vdp_pixel(&transport,true))return;
 GameClock clock;
 uint32_t report=start_clock(&clock);unsigned frames=0,fps10=0;
 while(vdp_getKeyCode()!=27){
  uint8_t steps=due_steps(&clock);
  if(!steps)continue;
  while(steps--){
   arcade_tick(map,&clock.previous);
   if(options.sound&&!sound_flush())return;
  }
  if(diag_reset_pending){frames=0;report=getsysvar_time();diag_reset_pending=false;}
  unsigned n=(screen==PLAY||screen==GAMEOVER)?render():menu_render();
  if(!submit(n)){if(transport.status!=AV_VDP_OK)break;continue;}
  if(options.diagnostics&&screen==PLAY){
   frames++;uint32_t now=getsysvar_time();
   if(now-report>=120){fps10=(unsigned)((uint32_t)frames*1200/(now-report));diag_report(fps10);frames=0;report=now;}
  }else if(options.diagnostics){frames=0;report=getsysvar_time();}
 }
 /* Esc or transport failure: restore sound ownership before shutdown. */
 if(screen==DEMO)leave_demo();
}

int main(int argc,char **argv){
 int parsed=options_parse(argc,argv);if(parsed)return parsed<0?1:0;
 if(!init_layout())return 1;
 startup_config=options;
 bool synced=false;
 av_vdp_init(&transport);
 if(!av_vdp_enter(&transport))goto leave;
 vdp_define_colour(0,255,0,0,0);vdp_define_colour(1,255,170,170,170);vdp_define_colour(2,255,255,255,255);vdp_define_colour(3,255,255,0,0);
 init();init_ufo();init_hud_ship();
 bool ready=vectorfont_init(&transport,&layout.display);
 if(!ready)goto cleanup;
 if(options.sound&&!sound_init(&transport)){
  ready=false;
  sound_shutdown(); /* Release only the confirmed prefix, even on failure. */
  goto cleanup;
 }
#ifdef AGONOIDS_DEVELOPMENT
 Benchmark result;
 BenchmarkFile file;
 av_report_env env;
 size_t report=0;
 if(benchmark_config.profile){
  if(benchmark_request.directory)av_report_env_read(&env,av_mos_env_read,NULL);
  report=run_benchmark(&result);
 }else
#endif
  run_interactive();
 /* Release before DONE. A failed fence permits only the owner's emergency stop. */
 if(options.sound&&!sound_shutdown()){ready=false;goto cleanup;}
 if(transport.status!=AV_VDP_OK)goto leave;
#ifdef AGONOIDS_DEVELOPMENT
 if(benchmark_config.profile){
  if(report&&!submit(report)){result.status=BENCH_RESULT_TEXT;report=0;}
  /* Only now is the packet buffer free, including on the error paths. */
  if(benchmark_request.directory)benchmark_save(&result,&env,HIT_KERNEL,&file,cmd,sizeof cmd);
  else file.status=AV_CSV_DISABLED;
  if(report)while(vdp_getKeyCode()!=27){}
 }
#endif
cleanup:
 /* A local setup failure still owns the uploaded prefix. A failed
  * transport or unanswered final fence forbids even a single CLEAR. */
 if(transport.status!=AV_VDP_OK)goto leave;
 if(av_vdp_pixel(&transport,true)&&vectorfont_shutdown()){
  for(int i=0;i<9;i++)vdp_adv_clear_buffer(BASE+i);
  for(int i=0;i<128;i++)vdp_adv_clear_buffer(SHIP+i);
  vdp_adv_clear_buffer(UFO);vdp_adv_clear_buffer(UFO+1);vdp_adv_clear_buffer(HUD_SHIP);
  synced=ready;
 }
leave:
 /* Leave attempts text mode even after a timeout and preserves its cause. */
 if(!av_vdp_leave(&transport)||!synced){
  puts(transport.status==AV_VDP_TIMEOUT?"AGONOIDS: VDP timeout":"AGONOIDS: VDP error");
  return 2;
 }
#ifdef AGONOIDS_DEVELOPMENT
 if(benchmark_config.profile)return benchmark_exit(result.status,&file);
#endif
 return 0;
}
