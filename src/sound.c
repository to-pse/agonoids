/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "../include/sound.h"
#include <agon/vdp.h>
static unsigned pulse_age,pulse_phase;
static uint8_t shot, extra, thrust_active[2], thrust_fade[2];
void sound_init(void){
 for(int i=0;i<4;i++){vdp_audio_enable_channel(i);vdp_audio_reset_channel(i);}
 vdp_audio_set_waveform(0,VDP_AUDIO_WAVEFORM_SQUARE);
 vdp_audio_set_waveform(1,VDP_AUDIO_WAVEFORM_VICNOISE);
 vdp_audio_set_waveform(2,VDP_AUDIO_WAVEFORM_NOISE);
 vdp_audio_set_waveform(3,VDP_AUDIO_WAVEFORM_TRIANGLE);
 vdp_audio_volume_envelope_ADSR(1,0,70,25,40);
 vdp_audio_volume_envelope_ADSR(2,0,180,20,80);
 for(int i=0;i<2;i++){vdp_audio_enable_channel(7+i);vdp_audio_reset_channel(7+i);vdp_audio_set_waveform(7+i,VDP_AUDIO_WAVEFORM_VICNOISE);thrust_active[i]=thrust_fade[i]=0;}
 vdp_audio_enable_channel(9);vdp_audio_reset_channel(9);vdp_audio_set_waveform(9,VDP_AUDIO_WAVEFORM_TRIANGLE);
 pulse_age=pulse_phase=0;
 shot=extra=0;
}
void sound_shoot(void){vdp_audio_play_note(0,40,1300,85);shot=5;}
void sound_hit(uint8_t kind){vdp_audio_play_note(1,55,180+kind*240,300-kind*90);}
void sound_explosion(void){vdp_audio_play_note(2,65,90,450);}
void sound_extra_life(void){vdp_audio_play_note(3,50,440,95);extra=18;}
void sound_tick(void){for(int i=0;i<2;i++)if(thrust_fade[i]){--thrust_fade[i];vdp_audio_set_volume(7+i,thrust_fade[i]*7);}if(shot){shot--;if(shot)vdp_audio_set_frequency(0,350+shot*170);}if(extra){extra--;if(extra==12)vdp_audio_play_note(3,50,660,95);if(extra==6)vdp_audio_play_note(3,50,880,95);}}
void sound_thrust(unsigned player,int active){
 if(player>=2||thrust_active[player]==!!active)return;
 unsigned channel=7+player;
 thrust_active[player]=!!active;
 if(active){thrust_fade[player]=0;vdp_audio_play_note(channel,22,110,65535);}
 else thrust_fade[player]=3;
}
void sound_thrust_stop(unsigned player){if(player>=2)return;if(thrust_active[player]||thrust_fade[player])vdp_audio_set_volume(7+player,0);thrust_active[player]=thrust_fade[player]=0;}
/* 60 Hz simulation ticks; no blocking or per-frame audio commands. */
void sound_pulse_tick(unsigned mass,unsigned initial,int last){
 if(!initial)return;
 if(mass>initial)mass=initial;
 unsigned interval=last?15:12+48*mass/initial;
 if(interval<15)interval=15;
 if(++pulse_age<interval)return;
 pulse_age=0;
 /* Skip a beat during the extra-life jingle; other effects have their own channels. */
 if(!extra)vdp_audio_play_note(9,28,pulse_phase?146:110,80);
 pulse_phase^=1;
}
void sound_pulse_stop(void){vdp_audio_set_volume(9,0);vdp_audio_reset_channel(9);vdp_audio_set_waveform(9,VDP_AUDIO_WAVEFORM_TRIANGLE);pulse_age=pulse_phase=0;}
void sound_shutdown(void){sound_pulse_stop();vdp_audio_disable_channel(9);for(int i=0;i<2;i++){sound_thrust_stop(i);vdp_audio_reset_channel(7+i);vdp_audio_disable_channel(7+i);}for(int i=0;i<4;i++){vdp_audio_reset_channel(i);vdp_audio_disable_channel(i);}}
