/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "../include/sound.h"
#include <agonvec/audio.h>

/* Slot numbers match the physical channels. The VDP owns note timing. */
static av_audio audio;
static av_audio_voice voices[]={
 {.channel=0,.wave=AV_AUDIO_SQUARE},    {.channel=1,.wave=AV_AUDIO_VIC_NOISE},
 {.channel=2,.wave=AV_AUDIO_NOISE},     {.channel=3,.wave=AV_AUDIO_TRIANGLE},
 {.channel=4,.wave=AV_AUDIO_TRIANGLE},  {.channel=5,.wave=AV_AUDIO_SQUARE},
 {.channel=6,.wave=AV_AUDIO_TRIANGLE},  {.channel=7,.wave=AV_AUDIO_VIC_NOISE},
 {.channel=8,.wave=AV_AUDIO_VIC_NOISE}, {.channel=9,.wave=AV_AUDIO_TRIANGLE}
};
static uint8_t wire[64]; /* Larger bursts flush early between command groups. */
static bool failed;
static unsigned pulse_age,pulse_phase;
static uint8_t shot, extra, thrust_active[2], thrust_fade[2];

bool sound_init(av_vdp *transport){
 static const uint8_t hit[]={AV_AUDIO_ADSR(1,0,70,25,40)};
 static const uint8_t explosion[]={AV_AUDIO_ADSR(2,0,180,20,80)};
 return av_audio_init(&audio,transport,voices,sizeof voices/sizeof *voices,wire,sizeof wire)
     && av_audio_config(&audio,hit,sizeof hit)
     && av_audio_config(&audio,explosion,sizeof explosion);
}

/* Latch errors until the step boundary. Release also handles partial setup
 * and is the only allowed audio operation after a transport failure. */
static void check(bool ok){if(!ok)failed=true;}
bool sound_flush(void){
 if(!failed)check(av_audio_flush(&audio));
 return !failed;
}
bool sound_shutdown(void){return av_audio_release(&audio)&&!failed;}

void sound_shoot(void){check(av_audio_play(&audio,0,40,1300,85));shot=5;}
void sound_hit(uint8_t kind){check(av_audio_play(&audio,1,55,180+kind*240,300-kind*90));}
void sound_explosion(void){check(av_audio_play(&audio,2,65,90,450));}
void sound_extra_life(void){check(av_audio_play(&audio,3,50,440,95));extra=18;}
void sound_ufo_start(bool small,unsigned frequency){
 check(av_audio_wave(&audio,4,small?AV_AUDIO_SQUARE:AV_AUDIO_TRIANGLE));
 check(av_audio_play(&audio,4,small?18:30,frequency,AV_AUDIO_FOREVER));
}
void sound_ufo_frequency(unsigned frequency){check(av_audio_frequency(&audio,4,frequency));}
void sound_ufo_stop(void){check(av_audio_stop(&audio,4));}
void sound_ufo_shoot(void){check(av_audio_play(&audio,5,35,600,70));}
void sound_hyperspace(void){check(av_audio_play(&audio,6,45,950,250));}
void sound_tick(void){
 for(int i=0;i<2;i++)if(thrust_fade[i]){
  --thrust_fade[i];
  check(av_audio_volume(&audio,7+i,thrust_fade[i]*7));
 }
 if(shot&&--shot)check(av_audio_frequency(&audio,0,350+shot*170));
 if(extra){
  extra--;
  if(extra==12)check(av_audio_play(&audio,3,50,660,95));
  if(extra==6)check(av_audio_play(&audio,3,50,880,95));
 }
}
void sound_thrust(unsigned player,int active){
 if(player>=2||thrust_active[player]==!!active)return;
 unsigned channel=7+player;
 thrust_active[player]=!!active;
 if(active){thrust_fade[player]=0;check(av_audio_play(&audio,channel,22,110,AV_AUDIO_FOREVER));}
 else thrust_fade[player]=3;
}
void sound_thrust_stop(unsigned player){
 if(player>=2)return;
 if(thrust_active[player]||thrust_fade[player])check(av_audio_stop(&audio,7+player));
 thrust_active[player]=thrust_fade[player]=0;
}
/* 60 Hz simulation ticks; no blocking or per-frame audio commands. */
void sound_pulse_tick(unsigned mass,unsigned initial,int last){
 if(!initial)return;
 if(mass>initial)mass=initial;
 unsigned interval=last?15:12+48*mass/initial;
 if(interval<15)interval=15;
 if(++pulse_age<interval)return;
 pulse_age=0;
 /* Skip a beat during the extra-life jingle; other effects have their own channels. */
 if(!extra)check(av_audio_play(&audio,9,28,pulse_phase?146:110,80));
 pulse_phase^=1;
}
void sound_pulse_stop(void){check(av_audio_stop(&audio,9));pulse_age=pulse_phase=0;}
