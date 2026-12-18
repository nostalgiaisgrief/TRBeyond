#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "tr2_scores.h"

static char score_path[MAX_PATH];
static Tr2AssaultScores saved_scores;
void tr2_home_score_path(const char *path){
 snprintf(score_path,sizeof score_path,"%s",path);memset(&saved_scores,0,sizeof saved_scores);
 if(!score_path[0])return;
 saved_scores.total=GetPrivateProfileIntA("Assault","Finishes",0,score_path);
 for(int i=0;i<10;i++){char key[32];snprintf(key,sizeof key,"Time%d",i);saved_scores.times[i]=GetPrivateProfileIntA("Assault",key,0,score_path);
  snprintf(key,sizeof key,"Finish%d",i);saved_scores.finishes[i]=GetPrivateProfileIntA("Assault",key,0,score_path);}
}
void tr2_scores_save(const Tr2AssaultScores *scores){
 saved_scores=*scores;if(!score_path[0])return;
 char value[32],key[32];snprintf(value,sizeof value,"%u",saved_scores.total);WritePrivateProfileStringA("Assault","Finishes",value,score_path);
 for(int i=0;i<10;i++){snprintf(key,sizeof key,"Time%d",i);snprintf(value,sizeof value,"%u",saved_scores.times[i]);WritePrivateProfileStringA("Assault",key,value,score_path);
  snprintf(key,sizeof key,"Finish%d",i);snprintf(value,sizeof value,"%u",saved_scores.finishes[i]);WritePrivateProfileStringA("Assault",key,value,score_path);}
}
const Tr2AssaultScores *tr2_scores_saved(void){return &saved_scores;}
#ifdef TOMB_BUILD_TESTS
#include "../../../tests/tr2/tr2_scores_test.inc"
#endif
