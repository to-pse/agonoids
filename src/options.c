/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "../include/options.h"
#include "../include/version.h"
#include <agonvec/cli.h>
#include <agonvec/decimal.h>
#include <agonvec/mos_env.h>
#include <stdio.h>
#include <string.h>

GameOptions options={false,true,true,true,false,true,true,1,3,12345,AUTO_OFF,AUTO_RELAXED};
av_config resolved_config;
#ifdef AGONOIDS_DEVELOPMENT
unsigned benchmark_ticks;
#endif

typedef struct {
 GameOptions game;
 bool practice;
#ifdef AGONOIDS_DEVELOPMENT
 unsigned ticks;
#endif
} ParsedOptions;

#define FLAG(handler,field,enabled) \
 static av_cli_status handler(av_cli_args *args,void *ctx,const char *value){ \
  (void)args; (void)value; \
  ((ParsedOptions *)ctx)->game.field=enabled; \
  return AV_CLI_OK; \
 }
#define SWITCH(field) FLAG(enable_##field,field,true) FLAG(disable_##field,field,false)
SWITCH(diagnostics)
SWITCH(damping)
SWITCH(sound)
SWITCH(ufo)
SWITCH(hyperspace)
SWITCH(highscore)
#undef SWITCH
#undef FLAG

static av_cli_status auto_mode(av_cli_args *args,void *ctx,const char *value){
 (void)args;
 ParsedOptions *p=ctx;
 if(!strcmp(value,"off"))p->game.auto_mode=AUTO_OFF;
 else if(!strcmp(value,"evade"))p->game.auto_mode=AUTO_EVADE;
 else if(!strcmp(value,"fire"))p->game.auto_mode=AUTO_FIRE;
 else if(!strcmp(value,"full"))p->game.auto_mode=AUTO_FULL;
 else return AV_CLI_INVALID;
 return AV_CLI_OK;
}

static av_cli_status auto_timing(av_cli_args *args,void *ctx,const char *value){
 (void)args;
 ParsedOptions *p=ctx;
 if(!strcmp(value,"fast"))p->game.auto_timing=AUTO_FAST;
 else if(!strcmp(value,"relaxed"))p->game.auto_timing=AUTO_RELAXED;
 else if(!strcmp(value,"slow"))p->game.auto_timing=AUTO_SLOW;
 else return AV_CLI_INVALID;
 return AV_CLI_OK;
}

static av_cli_status practice_number(ParsedOptions *p,const char *value,unsigned max,unsigned *out){
 uint32_t n;
 if(!av_decimal_u32(value,strlen(value),1,max,&n))return AV_CLI_INVALID;
 *out=(unsigned)n;
 p->practice=true;
 return AV_CLI_OK;
}

static av_cli_status start_wave(av_cli_args *args,void *ctx,const char *value){
 (void)args;
 ParsedOptions *p=ctx;
 return practice_number(p,value,999,&p->game.start_wave);
}

static av_cli_status lives(av_cli_args *args,void *ctx,const char *value){
 (void)args;
 ParsedOptions *p=ctx;
 return practice_number(p,value,99,&p->game.lives);
}

#ifdef AGONOIDS_DEVELOPMENT
static av_cli_status benchmark(av_cli_args *args,void *ctx,const char *value){
 (void)args;
 ParsedOptions *p=ctx;
 return practice_number(p,value,1000000,&p->ticks);
}
#endif

/* Keep the game's grouped help and exact MOS output below. */
#define FLAGS(name,field) \
 &(const av_cli_option){name,NULL,"",enable_##field}, \
 &(const av_cli_option){"no-" name,NULL,"",disable_##field}
static const av_cli_option *const descriptors[]={
 &av_cli_help, &av_cli_version, &av_cli_aspect, &av_cli_seed,
 FLAGS("diag",diagnostics), FLAGS("damping",damping), FLAGS("sound",sound),
 FLAGS("ufo",ufo), FLAGS("hyperspace",hyperspace), FLAGS("highscore",highscore),
 &(const av_cli_option){"auto","off|evade|fire|full","",auto_mode},
 &(const av_cli_option){"auto-timing","fast|relaxed|slow","",auto_timing},
 &(const av_cli_option){"start-wave","N","1..999",start_wave},
 &(const av_cli_option){"lives","N","1..99",lives},
#ifdef AGONOIDS_DEVELOPMENT
 &(const av_cli_option){"benchmark","N","1..1000000",benchmark},
#endif
 NULL
};
#undef FLAGS

int options_parse(int argc,char **argv){
 ParsedOptions parsed={.game=options};
#ifdef AGONOIDS_DEVELOPMENT
 /* Select defaults only. The descriptor validates every budget in order. */
 for(int i=1;i<argc;i++)if(!strncmp(argv[i],"--benchmark=",12)){
  parsed.game.seed=123;parsed.game.seed_set=true;
  parsed.game.auto_mode=AUTO_FULL;parsed.game.auto_timing=AUTO_FAST;parsed.game.sound=false;
  break;
 }
#endif
 av_cli_args args;
 av_cli_status status=av_cli_parse(&args,argc,argv,descriptors,&parsed);
 if(status==AV_CLI_HELP){
  puts("AGONOIDS " AGONOIDS_VERSION "\nUsage: agonoids [options]\n--help / --version\n"
       "--aspect=4:3|16:9 [4:3]  16:9 rendering not yet enabled\n"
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
 if(status==AV_CLI_VERSION){puts("AGONOIDS " AGONOIDS_VERSION);return 1;}
 if(status!=AV_CLI_OK){
  fputs("Invalid option: ",stdout);puts(argv[args.error_index]);puts("Use --help");
  return -1;
 }
 const av_config_profile *profile=NULL;
#ifdef AGONOIDS_DEVELOPMENT
 /* Even an unlocked profile skips the aspect environment, but not metadata. */
 static const av_config_profile benchmark_profile={AV_ASPECT_UNSET};
 if(parsed.ticks)profile=&benchmark_profile;
#endif
 if(av_config_resolve(&resolved_config,&args.config,profile,av_mos_env_read,NULL)!=AV_CONFIG_OK){
  puts("Invalid configuration");
  return -1;
 }
 if(args.seed){
  parsed.game.seed=args.seed;
  parsed.game.seed_set=true;
 }
 if(args.seed||parsed.practice)parsed.game.highscore=false;
#ifdef AGONOIDS_DEVELOPMENT
 if(parsed.ticks)parsed.game.diagnostics=false;
 benchmark_ticks=parsed.ticks;
#endif
 options=parsed.game;
 return 0;
}
