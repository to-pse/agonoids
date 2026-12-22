/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "../include/options.h"
#include "../include/version.h"
#include <stdio.h>
#include <string.h>
GameOptions options={false,true,true,true,false,true,true,1,3,12345,AUTO_OFF,AUTO_RELAXED};
#ifdef AGONOIDS_DEVELOPMENT
unsigned benchmark_ticks;
#endif
static int number(const char *s,unsigned long max,unsigned long *out){unsigned long n=0;if(!*s)return 0;while(*s){unsigned d=(unsigned)(*s++-'0');if(d>9||n>(max-d)/10)return 0;n=n*10+d;}if(!n||n>max)return 0;*out=n;return 1;}
int options_parse(int argc,char **argv){
#ifdef AGONOIDS_DEVELOPMENT
 /* Apply benchmark defaults before explicit options, regardless of order. */
 for(int i=1;i<argc;i++)if(!strncmp(argv[i],"--benchmark=",12)){
  options.seed=123;options.seed_set=true;
  options.auto_mode=AUTO_FULL;options.auto_timing=AUTO_FAST;options.sound=false;
  break;
 }
#endif
 bool practice=false;for(unsigned i=1;i<(unsigned)argc;i++){const char *a=argv[i];unsigned long n;
 if(!strcmp(a,"--help")){
  puts("AGONOIDS " AGONOIDS_VERSION "\nUsage: agonoids [options]\n--help / --version\n"
       "--[no-]diag       [off]\n--[no-]damping    [on]\n--[no-]sound      [on]\n"
       "--[no-]ufo        [on]\n--[no-]hyperspace [on]\n--[no-]highscore  [on]\n"
       "--auto=off|evade|fire|full [off]\n--auto-timing=fast|relaxed|slow [relaxed]\n"
       "--seed=N          1..65535\n--start-wave=N    1..999\n--lives=N         1..99\n"
#ifdef AGONOIDS_DEVELOPMENT
       "--benchmark=N     1..1000000 ticks [seed 123, full/fast, silent]\n"
       "Seed, wave, lives or benchmark disables highscore saving."
#else
       "Seed, wave or lives disables highscore saving."
#endif
  );
  return 1;
 }
 if(!strcmp(a,"--version")){puts("AGONOIDS " AGONOIDS_VERSION);return 1;}
#define FLAG(name,field) if(!strcmp(a,"--" name)){options.field=true;continue;}if(!strcmp(a,"--no-" name)){options.field=false;continue;}
 FLAG("hyperspace",hyperspace) FLAG("ufo",ufo) FLAG("diag",diagnostics) FLAG("damping",damping) FLAG("sound",sound) FLAG("highscore",highscore)
#undef FLAG
 if(!strcmp(a,"--auto-timing=fast")){options.auto_timing=AUTO_FAST;continue;}
 if(!strcmp(a,"--auto-timing=relaxed")){options.auto_timing=AUTO_RELAXED;continue;}
 if(!strcmp(a,"--auto-timing=slow")){options.auto_timing=AUTO_SLOW;continue;}
 if(!strcmp(a,"--auto=off")){options.auto_mode=AUTO_OFF;continue;}
 if(!strcmp(a,"--auto=evade")){options.auto_mode=AUTO_EVADE;continue;}
 if(!strcmp(a,"--auto=full")){options.auto_mode=AUTO_FULL;continue;}
 if(!strcmp(a,"--auto=fire")){options.auto_mode=AUTO_FIRE;continue;}
 if(!strncmp(a,"--seed=",7)&&number(a+7,65535,&n)){options.seed=(uint16_t)n;options.seed_set=true;practice=true;continue;}
 if(!strncmp(a,"--start-wave=",13)&&number(a+13,999,&n)){options.start_wave=(unsigned)n;practice=true;continue;}
 if(!strncmp(a,"--lives=",8)&&number(a+8,99,&n)){options.lives=(unsigned)n;practice=true;continue;}
#ifdef AGONOIDS_DEVELOPMENT
 if(!strncmp(a,"--benchmark=",12)&&number(a+12,1000000UL,&n)){benchmark_ticks=(unsigned)n;practice=true;continue;}
#endif
 fputs("Invalid option: ",stdout);puts(a);puts("Use --help");return -1;
 }if(practice)options.highscore=false;
#ifdef AGONOIDS_DEVELOPMENT
 if(benchmark_ticks)options.diagnostics=false;
#endif
 return 0;}
