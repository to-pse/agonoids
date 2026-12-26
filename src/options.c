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

GameOptions options={
 .damping=true,.sound=true,.highscore=true,.ufo=true,.hyperspace=true,.hyperspace_down=true,
 .start_wave=1,.lives=3,.seed=12345,.auto_mode=AUTO_OFF,.auto_timing=AUTO_RELAXED
};
av_config resolved_config;
#ifdef AGONOIDS_DEVELOPMENT
#include <agonvec/csv.h>
av_benchmark_result benchmark_config;
BenchmarkRequest benchmark_request;
/* Profile IDs are the starting waves. */
static const av_benchmark_profile profiles[]={
 {"w1",1,3600,123,true,AV_BENCHMARK_STEPS|AV_BENCHMARK_SEED},
 {"w10",10,3600,4242,true,AV_BENCHMARK_STEPS|AV_BENCHMARK_SEED},
 {0}
};
#endif

typedef struct {
 GameOptions game;
 bool practice,hyperspace_down_set;
#ifdef AGONOIDS_DEVELOPMENT
 av_benchmark_cli request;
 BenchmarkRequest csv;
 bool legacy,csv_set;
#endif
} ParsedOptions;

#define FLAG(handler,field,enabled,mark) \
 static av_cli_status handler(av_cli_args *args,void *ctx,const char *value){ \
  (void)args; (void)value; \
  ParsedOptions *p=ctx; \
  p->game.field=enabled; mark; \
  return AV_CLI_OK; \
 }
#ifdef AGONOIDS_DEVELOPMENT
#define MARK(field) p->csv.field##_set=true
#else
#define MARK(field)
#endif
#define SWITCH(field) FLAG(enable_##field,field,true,MARK(field)) FLAG(disable_##field,field,false,MARK(field))
SWITCH(diagnostics)
SWITCH(damping)
SWITCH(sound)
SWITCH(ufo)
SWITCH(hyperspace)
SWITCH(highscore)
FLAG(enable_hyperspace_down,hyperspace_down,true,p->hyperspace_down_set=true)
FLAG(disable_hyperspace_down,hyperspace_down,false,p->hyperspace_down_set=true)
#undef MARK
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
#ifdef AGONOIDS_DEVELOPMENT
 p->csv.mode_set=true;
#endif
 return AV_CLI_OK;
}

static av_cli_status auto_timing(av_cli_args *args,void *ctx,const char *value){
 (void)args;
 ParsedOptions *p=ctx;
 if(!strcmp(value,"fast"))p->game.auto_timing=AUTO_FAST;
 else if(!strcmp(value,"relaxed"))p->game.auto_timing=AUTO_RELAXED;
 else if(!strcmp(value,"slow"))p->game.auto_timing=AUTO_SLOW;
 else return AV_CLI_INVALID;
#ifdef AGONOIDS_DEVELOPMENT
 p->csv.timing_set=true;
#endif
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
#ifdef AGONOIDS_DEVELOPMENT
 p->csv.wave_set=true;
#endif
 return practice_number(p,value,999,&p->game.start_wave);
}

static av_cli_status lives(av_cli_args *args,void *ctx,const char *value){
 (void)args;
 ParsedOptions *p=ctx;
#ifdef AGONOIDS_DEVELOPMENT
 p->csv.lives_set=true;
#endif
 return practice_number(p,value,99,&p->game.lives);
}

#ifdef AGONOIDS_DEVELOPMENT
/* Syntax only. Directory existence is checked by the writer after the run. */
static bool csv_directory(const char *s){
 if(*s!='/')return false;
 if(!s[1])return true;
 size_t n=1;
 for(;s[n];++n){
  if(n+sizeof("/" BENCHMARK_STEM "-000000.csv")>AV_CSV_PATH_MAX)return false;
  char c=s[n];
  if(c=='/'){
   if(s[n-1]=='/'||s[n-1]=='.')return false;
  }else if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||
             c=='_'||c=='-'||c=='.'))return false;
 }
 return s[n-1]!='/'&&s[n-1]!='.';
}

static av_cli_status export_option(av_cli_args *args,void *ctx,const char *value){
 (void)args;
 ParsedOptions *p=ctx;
 if(p->csv_set||(value&&!csv_directory(value)))return AV_CLI_INVALID;
 p->csv_set=true;
 p->csv.directory=value; /* flag without value: --no-benchmark-csv */
 return AV_CLI_OK;
}

/* Keep frames * 1200 in range. Check every occurrence, even if superseded. */
static av_cli_status budget(av_cli_args *args,ParsedOptions *p,const char *value){
 av_cli_status status=av_cli_benchmark_steps.apply(args,&p->request,value);
 return p->request.steps>1000000 ? AV_CLI_INVALID : status;
}

static av_cli_status benchmark_steps(av_cli_args *args,void *ctx,const char *value){
 ParsedOptions *p=ctx;
 return p->legacy ? AV_CLI_INVALID : budget(args,p,value);
}

static av_cli_status benchmark(av_cli_args *args,void *ctx,const char *value){
 ParsedOptions *p=ctx;
 /* Reserve digit-leading arguments for legacy decimal budgets. Never mix
  * this shorthand with a profile selector or a separate step override. */
 if(value && *value>='0' && *value<='9'){
  if(!p->legacy && (p->request.requested||p->request.steps))return AV_CLI_INVALID;
  p->legacy=true;
  p->request.requested=true;
  return budget(args,p,value);
 }
 if(p->legacy)return AV_CLI_INVALID;
 return av_cli_benchmark.apply(args,&p->request,value);
}

static void benchmark_defaults(ParsedOptions *p,av_benchmark_result *result){
 GameOptions *g=&p->game;
 if(!p->csv.wave_set)g->start_wave=result->profile->id;
 if(!p->csv.mode_set)g->auto_mode=AUTO_FULL;
 if(!p->csv.timing_set)g->auto_timing=AUTO_FAST;
 if(!p->csv.sound_set)g->sound=false;
 g->seed=result->seed;
 g->seed_set=true;
 g->diagnostics=g->highscore=false;
 if(resolved_config.aspect.value!=AV_ASPECT_4_3||
    g->start_wave!=result->profile->id||g->lives!=3||g->auto_mode!=AUTO_FULL||
    g->auto_timing!=AUTO_FAST||g->sound||!g->ufo||!g->damping||!g->hyperspace){
  result->modified=true;
  result->reference=false;
 }
}
#endif

/* Keep the game's grouped help and exact MOS output below. */
#define FLAGS(name,field) \
 &(const av_cli_option){name,NULL,"",enable_##field}, \
 &(const av_cli_option){"no-" name,NULL,"",disable_##field}
static const av_cli_option *const descriptors[]={
 &av_cli_help, &av_cli_version, &av_cli_aspect, &av_cli_seed,
 FLAGS("diag",diagnostics), FLAGS("damping",damping), FLAGS("sound",sound),
 FLAGS("ufo",ufo), FLAGS("hyperspace",hyperspace), FLAGS("hyperspace-down",hyperspace_down),
 FLAGS("highscore",highscore),
 &(const av_cli_option){"auto","off|evade|fire|full","",auto_mode},
 &(const av_cli_option){"auto-timing","fast|relaxed|slow","",auto_timing},
 &(const av_cli_option){"start-wave","N","1..999",start_wave},
 &(const av_cli_option){"lives","N","1..99",lives},
#ifdef AGONOIDS_DEVELOPMENT
 &(const av_cli_option){"benchmark",AV_CLI_OPTIONAL("NAME|N"),"",benchmark},
 &(const av_cli_option){"benchmark-steps","N","1..1000000",benchmark_steps},
 &(const av_cli_option){"benchmark-csv","PATH","",export_option},
 &(const av_cli_option){"no-benchmark-csv",NULL,"",export_option},
#endif
 NULL
};
#undef FLAGS

int options_parse(int argc,char **argv){
 ParsedOptions parsed={.game=options};
 av_cli_args args;
 av_cli_status status=av_cli_parse(&args,argc,argv,descriptors,&parsed);
 if(status==AV_CLI_HELP){
  puts("AGONOIDS " AGONOIDS_VERSION "\nUsage: agonoids [options]\n--help / --version\n"
       "--aspect=4:3|16:9 [AgonVec$Aspect or 4:3; benchmarks skip environment]\n"
       "--[no-]diag       [off]\n--[no-]damping    [on]\n--[no-]sound      [on]\n"
       "--[no-]ufo        [on]\n--[no-]hyperspace [on; all triggers]\n"
       "--[no-]hyperspace-down  joystick Down only [on]\n"
       "  Overrides SET AgonVec$HyperspaceDown on|off\n"
       "--[no-]highscore  [on]\n"
       "--auto=off|evade|fire|full [off]\n--auto-timing=fast|relaxed|slow [relaxed]\n"
       "--seed=N          1..65535\n--start-wave=N    1..999\n--lives=N         1..99\n"
#ifdef AGONOIDS_DEVELOPMENT
       "--benchmark[=w1|w10]  3600 steps, full/fast, silent [w1]\n"
       "--benchmark-steps=N   1..1000000, requires a benchmark\n"
       "--benchmark=N         legacy w1 budget; do not mix forms\n"
       "--benchmark-csv=PATH  existing absolute directory [/]\n"
       "--no-benchmark-csv   disable automatic benchmark export\n"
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
 av_benchmark_result result;
 av_benchmark_status resolved=av_benchmark_resolve(&result,profiles,&parsed.request,&args);
 if(resolved!=AV_BENCHMARK_OK){
  puts(resolved==AV_BENCHMARK_NOT_REQUESTED ? "--benchmark-steps requires --benchmark"
                                           : "Invalid benchmark profile");
  puts("Use --help");
  return -1;
 }
 /* Even an unlocked profile skips the aspect environment, but not metadata. */
 static const av_config_profile benchmark_profile={AV_ASPECT_UNSET};
 if(parsed.csv_set&&!result.profile){
  puts("CSV options require --benchmark");
  return -1;
 }
 if(result.profile){
  profile=&benchmark_profile;
  parsed.csv.game=parsed.game;
  parsed.csv.game.seed=args.seed;
  parsed.csv.aspect=args.config.aspect;
  parsed.csv.steps=parsed.request.steps;
  parsed.csv.selection=parsed.legacy?"legacy":parsed.request.name?"named":"default";
  if(!parsed.csv_set)parsed.csv.directory="/";
 }
#endif
 if(av_config_resolve(&resolved_config,&args.config,profile,av_mos_env_read,NULL)!=AV_CONFIG_OK){
  puts("Invalid configuration");
  return -1;
 }
 if(!profile&&!parsed.hyperspace_down_set){
  char value[sizeof "off"];
  if(av_mos_env_read(NULL,"AgonVec$HyperspaceDown",value,sizeof value)==AV_ENV_OK)
   parsed.game.hyperspace_down=strcmp(value,"off")!=0;
 }
 if(args.seed){
  parsed.game.seed=args.seed;
  parsed.game.seed_set=true;
 }
 if(args.seed||parsed.practice)parsed.game.highscore=false;
#ifdef AGONOIDS_DEVELOPMENT
 if(result.profile)benchmark_defaults(&parsed,&result);
 benchmark_request=parsed.csv;
 benchmark_config=result;
#endif
 options=parsed.game;
 return 0;
}
