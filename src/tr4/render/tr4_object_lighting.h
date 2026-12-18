#ifndef TR4_OBJECT_LIGHTING_H
#define TR4_OBJECT_LIGHTING_H
#include <stdint.h>
#include <string.h>
#include <math.h>

/* tomb4.exe 478570 / 478750 / 4786a0. Packed records also permit bytewise
   differential checks against the original object light lists. */
#pragma pack(push,1)
typedef struct {
 float position[3],color[3];int32_t shadow;
 float inner,outer,theta,phi,cutoff,direction[3];
 int32_t world[3],axis[3];uint8_t kind,pad;
} Tr4RoomLight;
typedef struct {
 float position[3],color[3];int32_t shadow;
 float inner,outer,theta,phi,cutoff,direction[3];
 int32_t world[3],axis[3];float target[3],delta[3];
 int32_t remaining;uint8_t kind,active;int32_t relative[3],distance2;
} Tr4ObjectLight;
#pragma pack(pop)
_Static_assert(sizeof(Tr4RoomLight)==86,"TR4 room light layout");
_Static_assert(sizeof(Tr4ObjectLight)==130,"TR4 object light layout");
typedef struct {int32_t value[3];uint32_t color;int32_t delta[3],remaining;} Tr4Ambient;
static void tr4_ambient_update(Tr4Ambient *s,uint32_t target){
 if(s->color==target)return;
 if(s->remaining==-1){s->color=target;s->remaining=0;return;}
 if(!s->remaining){
  for(int i=0;i<3;i++){int shift=16-i*8;s->value[i]=(s->color>>shift)&255;s->delta[i]=((target>>shift)&255)-s->value[i];s->value[i]*=8;}
  s->remaining=8;
 }
 for(int i=0;i<3;i++)s->value[i]+=s->delta[i];
 s->color=((uint32_t)(s->value[0]>>3)<<16)|((uint32_t)(s->value[1]>>3)<<8)|(uint32_t)(s->value[2]>>3);
 s->remaining--;
}
static void tr4_object_light_fade(Tr4ObjectLight *lights,int count){
 for(int i=0;i<count;i++){
  Tr4ObjectLight *l=lights+i;if(!l->active||!l->remaining)continue;
  if(l->kind==3)l->shadow+=l->axis[1];
  else for(int j=0;j<3;j++)l->color[j]+=l->delta[j];
  l->remaining--;
  if(l->kind==3?l->shadow<=0:(l->color[0]<=0&&l->color[1]<=0&&l->color[2]<=0))l->active=0;
 }
}
static void tr4_object_light_leave(Tr4ObjectLight *lights,int count){
 for(int i=0;i<count;i++){
  Tr4ObjectLight *l=lights+i;if(!l->active)continue;
  if(l->kind==3)l->axis[1]=(-l->shadow)>>3;
  else for(int j=0;j<3;j++){l->delta[j]=l->color[j]*-.125f;l->target[j]=0;}
  l->remaining=8;
 }
}
static void tr4_object_light_init(Tr4ObjectLight *l,const Tr4RoomLight *source){
 memset(l,0,sizeof *l);memcpy(l,source,84);
 for(int j=0;j<3;j++)l->target[j]=source->color[j];
 l->shadow=source->shadow*8;l->kind=source->kind;
 if(l->kind==3)l->axis[0]=source->shadow;
}
static void tr4_object_light_update(Tr4ObjectLight *lights,int count,const int32_t position[3]){
 for(int i=0;i<count;i++){
  Tr4ObjectLight *l=lights+i;uint32_t square=0;
  for(int j=0;j<3;j++){l->relative[j]=l->world[j]-position[j];square+=(uint32_t)((int64_t)l->relative[j]*l->relative[j]);}
  l->distance2=(int32_t)square;int inside=1;
  if(l->kind==1||l->kind==3)inside=(double)l->distance2<=(double)l->outer*l->outer;
  else if(l->kind==2){
   inside=(double)l->distance2<=(double)l->cutoff*l->cutoff;
   if(inside){
    double length=sqrt((double)l->relative[0]*l->relative[0]+(double)l->relative[1]*l->relative[1]+(double)l->relative[2]*l->relative[2]);
    float direction[3];for(int j=0;j<3;j++)direction[j]=length?(float)(-l->relative[j]/length):0;
    double dot=(double)direction[2]*l->direction[2]+(double)direction[1]*l->direction[1]+(double)direction[0]*l->direction[0];
    inside=dot>l->outer;
   }
  }
  if(inside&&!l->active){
   l->active=1;l->remaining=8;
   if(l->kind==3){l->axis[1]=l->axis[0];l->shadow=0;}
   else for(int j=0;j<3;j++){l->color[j]=0;l->delta[j]=l->target[j]*.125f;}
  }else if(!inside&&l->active&&!l->remaining){
   l->remaining=8;
   if(l->kind==3)l->axis[1]=(-l->shadow)>>3;
   else for(int j=0;j<3;j++)l->delta[j]=l->color[j]*-.125f;
  }
 }
 tr4_object_light_fade(lights,count);
}
/* 478b50: non-Lara point lights also raise ambient using their centre
   intensity (the executable's multiplier at 4a9360 is -255). */
static uint32_t tr4_object_light_ambient(uint32_t ambient,const Tr4ObjectLight *l,int object){
 int rgb[3]={(ambient>>16)&255,(ambient>>8)&255,ambient&255};
 uint32_t distance=l->distance2>0?(uint32_t)sqrt((double)l->distance2):0;
 if(l->kind==1&&object>=108){
  double strength=((double)l->outer-distance)/l->outer;
  if(strength<1.0)for(int j=0;j<3;j++){rgb[j]-=(int)(strength*l->color[j]*-255.0);if(rgb[j]>255)rgb[j]=255;}
 }else if(l->kind==3){
  int shade=l->shadow>>3;
  if((double)(int32_t)distance>=l->inner){
   int numerator=(int)((double)(int32_t)distance-l->outer);
   double denominator=((double)l->outer-l->inner)/-shade;
   shade=denominator?(int)(numerator/denominator):0;
  }
  for(int j=0;j<3;j++){rgb[j]-=shade;if(rgb[j]<0)rgb[j]=0;}
 }
 return ((uint32_t)rgb[0]<<16)|((uint32_t)rgb[1]<<8)|(uint32_t)rgb[2];
}
#endif
