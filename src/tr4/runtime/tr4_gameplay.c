/* TR4 animation 430b60 / state dispatch 449fc0. The abandoned local runtime
   supplied the initial reconstruction; differential checks use tomb4.exe. */
#include "tr4_gameplay.h"
_Static_assert(sizeof(Tr4Animation)==40,"Original animation record");
static void *read_array(FILE *f,uint32_t *count,unsigned stride){
 uint32_t bytes;if(fread(&bytes,4,1,f)!=1||bytes>32000000||bytes%stride)return NULL;
 void *data=malloc(bytes?bytes:1);if(!data)return NULL;
 if(fread(data,1,bytes,f)!=bytes){free(data);return NULL;}*count=bytes/stride;return data;
}
void tr4_gameplay_close(Tr4Gameplay *w){
 tr4_geo_close(&w->geometry);free(w->animations);free(w->states);free(w->dispatches);free(w->commands);free(w->frames);memset(w,0,sizeof *w);
}
int tr4_gameplay_load(Tr4Gameplay *w,const char *directory){
 memset(w,0,sizeof *w);char path[1024];FILE *f=NULL;
 if(snprintf(path,sizeof path,"%s/geometry.bin",directory)>=(int)sizeof path)goto bad;
 f=fopen(path,"rb");if(!f)goto bad;int ok=tr4_geo_load(&w->geometry,f);fclose(f);f=NULL;if(!ok)goto bad;
 if(snprintf(path,sizeof path,"%s/animation.bin",directory)>=(int)sizeof path)goto bad;
 f=fopen(path,"rb");if(!f)goto bad;char magic[4];if(fread(magic,1,4,f)!=4||memcmp(magic,"T4A2",4))goto bad;
 w->animations=read_array(f,&w->na,40);w->states=read_array(f,&w->ns,6);w->dispatches=read_array(f,&w->nd,8);w->commands=read_array(f,&w->nc,2);w->frames=read_array(f,&w->nf,2);
 if(!w->animations||!w->states||!w->dispatches||!w->commands||!w->frames||w->na<=11||fread(w->bones,1,sizeof w->bones,f)!=sizeof w->bones||fgetc(f)!=EOF)goto bad;
 for(uint32_t i=0;i<w->na;i++){
  const Tr4Animation *a=w->animations+i;
  if(a->offset%2||a->offset/2>=w->nf||a->next<0||(uint32_t)a->next>=w->na||a->num_states<0||a->states<0||(uint32_t)a->states+a->num_states>w->ns)goto bad;
 }
 fclose(f);return 1;
bad:if(f)fclose(f);tr4_gameplay_close(w);return 0;
}
int tr4_player_reset(const Tr4Gameplay *w,Tr4Player *p){
 if(w->na<=11)return 0;memset(p,0,sizeof *p);
 p->x=w->geometry.start[0];p->y=w->geometry.start[1];p->z=w->geometry.start[2];p->room=(int16_t)w->geometry.start[3];p->yaw=p->move_angle=(int16_t)w->geometry.start[4];
 p->animation=11;p->frame=w->animations[11].base;p->state=p->goal=w->animations[11].state;return 1;
}
static int speed_at(const Tr4Animation *a,int frame){return (int32_t)((uint32_t)a->velocity+(uint32_t)a->acceleration*(uint32_t)(frame-a->base))>>16;}
static unsigned command_size(int command){return command==1?3:command==2||command==5||command==6?2:0;}
int tr4_player_animate(const Tr4Gameplay *w,Tr4Player *p,Tr4AnimationEvent event,void *context){
 if(p->animation<0||(uint32_t)p->animation>=w->na)return 0;
 const Tr4Animation *a=w->animations+p->animation;p->frame=(int16_t)(p->frame+1);
 if(p->state!=p->goal)for(int i=0;i<a->num_states;i++){
  const int16_t *s=w->states+(a->states+i)*3;if(s[0]!=p->goal)continue;
  if(s[1]<0||s[2]<0||(uint32_t)s[2]+s[1]>w->nd)return 0;
  for(int j=0;j<s[1];j++){
   const int16_t *d=w->dispatches+(s[2]+j)*4;if(p->frame<d[0]||p->frame>d[1])continue;
   if(d[2]<0||(uint32_t)d[2]>=w->na)return 0;
   p->animation=d[2];p->frame=d[3];a=w->animations+p->animation;p->state=a->state;goto changed;
  }break;
 }
changed:
 if(p->frame>a->end){
  unsigned ci=(uint16_t)a->commands;
  for(int j=0;j<a->num_commands;j++){
   if(ci>=w->nc)return 0;int command=w->commands[ci++];unsigned n=command_size(command);if(ci+n>w->nc)return 0;
   if(command==1){
    int x=w->commands[ci],y=w->commands[ci+1],z=w->commands[ci+2];int sn=tr4_geo_sin(&w->geometry,p->yaw),cs=tr4_geo_cos(&w->geometry,p->yaw);
    p->x+=(int32_t)((uint32_t)x*(uint32_t)cs+(uint32_t)z*(uint32_t)sn)>>14;
    p->z+=(int32_t)((uint32_t)z*(uint32_t)cs-(uint32_t)x*(uint32_t)sn)>>14;p->y+=y;
   }else if(command==2){p->fall=p->fall_override?p->fall_override:w->commands[ci];p->fall_override=0;p->speed=w->commands[ci+1];p->gravity=1;}
   else if(command==3)p->gun_status=0;
   ci+=n;
  }
  p->animation=a->next;p->frame=a->next_frame;a=w->animations+p->animation;p->state=a->state;
 }
 unsigned ci=(uint16_t)a->commands;
 for(int j=0;j<a->num_commands;j++){
  if(ci>=w->nc)return 0;int command=w->commands[ci++];unsigned n=command_size(command);if(ci+n>w->nc)return 0;
  if((command==5||command==6)&&w->commands[ci]==p->frame&&event)event(context,command,(uint16_t)w->commands[ci+1],p);
  ci+=n;
 }
 if(p->gravity){p->speed=(int16_t)(p->speed-speed_at(a,p->frame-1)+speed_at(a,p->frame));p->fall=(int16_t)(p->fall+(p->fall>=128?1:6));p->y+=p->fall;}
 else p->speed=(int16_t)speed_at(a,p->frame);
 if(!p->moving){p->x+=tr4_geo_mul_shift(tr4_geo_sin(&w->geometry,p->move_angle),p->speed,14);p->z+=tr4_geo_mul_shift(tr4_geo_cos(&w->geometry,p->move_angle),p->speed,14);}
 return 1;
}
int tr4_player_frame_pose(const Tr4Gameplay *w,int animation,int frame,Tr4PoseMatrix out[15]){
 if(animation<0||(uint32_t)animation>=w->na)return 0;
 const Tr4Animation *a=w->animations+animation;if(!a->rate||frame<a->base||frame>a->end)return 0;
 uint64_t offset=a->offset/2+(uint64_t)((frame-a->base)/a->rate)*a->size;
 if(offset+9>w->nf)return 0;const int16_t *words=w->frames+offset;
 Tr4PoseMatrix m={{16384,0,0,0,0,16384,0,0,0,0,16384,0}},stack[15];unsigned depth=0;
 tr4_pose_translate(&m,words[6],words[7],words[8]);words+=9;
 for(int joint=0;joint<15;joint++){
  if(joint){const int32_t *b=w->bones[joint-1];if(b[0]&1){if(!depth)return 0;m=stack[--depth];}if(b[0]&2){if(depth>=15)return 0;stack[depth++]=m;}tr4_pose_translate(&m,b[1],b[2],b[3]);}
  /* 450760 bounds are the entire frame array, not the declared stride. */
  if(words>=w->frames+w->nf)return 0;uint16_t first=(uint16_t)*words++;int angles[3]={0};
  if(first>>14)angles[(first>>14)-1]=(first&4095)<<4;
  else{if(words>=w->frames+w->nf)return 0;uint32_t packed=((uint32_t)first<<16)|(uint16_t)*words++;angles[0]=((packed>>20)&1023)<<6;angles[1]=((packed>>10)&1023)<<6;angles[2]=(packed&1023)<<6;}
  tr4_pose_rotate(&w->geometry,&m,angles[1],1);tr4_pose_rotate(&w->geometry,&m,angles[0],0);tr4_pose_rotate(&w->geometry,&m,angles[2],2);out[joint]=m;
 }return 1;
}
