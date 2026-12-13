/* Copyright (C) 2026 Tobias Erichsen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <agon/mos.h>
#include "../include/highscore.h"
#include <stdio.h>
#include "../include/textformat.h"
#include <string.h>
#include <stdlib.h>
Highscore highscores[HS_COUNT];
const char initials_charset[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .-!?*&";
const unsigned initials_charset_count = sizeof initials_charset - 1;
#define FILE_HS "/agonoids.his"
#define FILE_TMP "/agonoids.tmp"
#define FILE_BAK "/agonoids.bak"
static int read_scores(const char *path){
 FILE *f=fopen(path,"r"); char line[64]; Highscore tmp[HS_COUNT]={0}; int n=0,ok=1;
 if(!f)return 0;
 if(!fgets(line,sizeof line,f)||strcmp(line,"AGONOIDS-HIGHSCORES-1\n"))ok=0;
 while(ok&&fgets(line,sizeof line,f)){
  char *end; unsigned long s;
  if(n>=HS_COUNT||strlen(line)<6||line[3]!=','||!strchr(line,'\n')){ok=0;break;}
  for(int i=0;i<3;i++)if(!strchr(initials_charset,line[i]))ok=0;
  if(line[4]<'0'||line[4]>'9'){ok=0;break;}
  s=strtoul(line+4,&end,10); if(*end!='\n'||!s||(n&&s>tmp[n-1].score)){ok=0;break;}
  memcpy(tmp[n].name,line,3);tmp[n].score=s;n++;
 }
 if(ferror(f))ok=0;fclose(f);if(ok)memcpy(highscores,tmp,sizeof tmp);return ok;
}
void hs_load(void){memset(highscores,0,sizeof highscores);if(!read_scores(FILE_HS))if(!read_scores(FILE_BAK))read_scores(FILE_TMP);}
int hs_rank(unsigned long score){if(!score)return -1;for(int i=0;i<HS_COUNT;i++)if(score>highscores[i].score)return i;return -1;}
int hs_insert(const char *name,unsigned long score){int r=hs_rank(score);if(r<0)return 0;for(int i=HS_COUNT-1;i>r;i--)highscores[i]=highscores[i-1];memcpy(highscores[r].name,name,3);highscores[r].name[3]=0;highscores[r].score=score;
 FILE *f=fopen(FILE_TMP,"w");if(!f)return 0;int ok=fputs("AGONOIDS-HIGHSCORES-1\n",f)>=0;for(int i=0;i<HS_COUNT&&highscores[i].score;i++){char line[32]; TextFormat tf; text_begin(&tf,line,sizeof line);
  char name[4]; memcpy(name,highscores[i].name,3); name[3]=0;
  text_add(&tf,name); text_add(&tf,","); text_uint(&tf,highscores[i].score,0,' '); text_add(&tf,"\n");
  if(fputs(line,f)<0)ok=0;}if(fclose(f))ok=0;if(!ok)return 0;
 /* Keep previous file until replacement has succeeded. */
 f=fopen(FILE_HS,"r");if(f){fclose(f);ffs_unlink(FILE_BAK);if(ffs_rename(FILE_HS,FILE_BAK))return 0;}
 if(ffs_rename(FILE_TMP,FILE_HS)){ffs_rename(FILE_BAK,FILE_HS);return 0;}return 1;
}
