#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "tr4_options.h"
Tr4Options tr4_options;
const char *tr4_control_names[18]={"Forward","Backward","Left","Right","Duck","Dash","Walk","Jump","Action","Draw Weapon","Use Flare","Look","Roll","Inventory","Step Left","Step Right","Pause","Select"};
static char options_path[2048];static int options_hidden;
static int bounded(int n,int maximum){return n<0?0:n>maximum?maximum:n;}
static const uint8_t defaults[18]={200,208,203,205,52,53,54,184,157,57,51,82,207,1,211,209,25,28};
void tr4_options_reset_keys(void){
 memcpy(tr4_options.scan,defaults,sizeof defaults);
 tr4_options_save();
}
void tr4_options_load(const char *root,int hidden){
 options_hidden=hidden;snprintf(options_path,sizeof options_path,"%s/saves/TR4/options.ini",root);
 tr4_options.music=40;tr4_options.sfx=80;tr4_options.quality=1;tr4_options.targeting=1;memcpy(tr4_options.scan,defaults,18);
 if(hidden)return;
 tr4_options.music=bounded((int)GetPrivateProfileIntA("Audio","Music",40,options_path),100);tr4_options.sfx=bounded((int)GetPrivateProfileIntA("Audio","SFX",80,options_path),100);
 tr4_options.quality=bounded((int)GetPrivateProfileIntA("Audio","Quality",1,options_path),2);tr4_options.targeting=bounded((int)GetPrivateProfileIntA("Controls","Targeting",1,options_path),1);
 for(int i=0;i<18;i++){char key[16];snprintf(key,sizeof key,"Key%d",i);unsigned scan=GetPrivateProfileIntA("Controls",key,defaults[i],options_path);if(scan&&scan<256)tr4_options.scan[i]=(uint8_t)scan;}
}
static void write_value(const char *section,const char *key,int value){char s[16];snprintf(s,sizeof s,"%d",value);WritePrivateProfileStringA(section,key,s,options_path);}
void tr4_options_save(void){
 if(options_hidden)return;char directory[2048];snprintf(directory,sizeof directory,"%s",options_path);char *end=strrchr(directory,'/');if(end){*end=0;char *parent=strrchr(directory,'/');if(parent){*parent=0;CreateDirectoryA(directory,NULL);*parent='/';}CreateDirectoryA(directory,NULL);}
 write_value("Audio","Music",tr4_options.music);write_value("Audio","SFX",tr4_options.sfx);write_value("Audio","Quality",tr4_options.quality);write_value("Controls","Targeting",tr4_options.targeting);
 for(int i=0;i<18;i++){char key[16];snprintf(key,sizeof key,"Key%d",i);write_value("Controls",key,tr4_options.scan[i]);}
}
void tr4_options_adjust(int row,int direction){
 /* 47c44a..47c695: clamped volume/quality; left=manual, right=automatic. */
 if(row==1)tr4_options.music=bounded(tr4_options.music+direction,100);
 if(row==2)tr4_options.sfx=bounded(tr4_options.sfx+direction,100);
 if(row==3)tr4_options.quality=bounded(tr4_options.quality+direction,2);
 if(row==4)tr4_options.targeting=direction>0;
 tr4_options_save();
}
void tr4_options_bind(int row,unsigned scan){if(row<0||row>=18||!scan||scan>=256)return;tr4_options.scan[row]=(uint8_t)scan;tr4_options_save();}
void tr4_options_key_name(int row,char *text,unsigned capacity){
 unsigned scan=tr4_options.scan[row];LONG key=(LONG)((scan&127)<<16);if(scan&128)key|=1L<<24;
 if(!GetKeyNameTextA(key,text,(int)capacity))snprintf(text,capacity,"%u",scan);
}
