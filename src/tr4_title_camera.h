#ifndef TR4_TITLE_CAMERA_H
#define TR4_TITLE_CAMERA_H
#include <stdint.h>
#include <string.h>
/* Original 40-byte flyby record, LoadCameras. */
typedef struct Tr4FlyRecord {
 int32_t eye[3],target[3];
 uint8_t sequence,camera;
 int16_t fov,roll,timer,speed;
 uint16_t flags;
 int32_t room;
} Tr4FlyRecord;
typedef struct Tr4TitleCamera {
 int sequence,first,last,current,knots[4],progress,pending;
 int32_t view[9];
 Tr4FlyRecord returning;
 int return_span;
 unsigned ticks;
} Tr4TitleCamera;
/* 460320: retain the original NOT/arithmetic-shift rounding. */
static inline int32_t tr4_spline(unsigned t,const int32_t p[4]){
 int32_t half=(~p[0])>>1;
 int32_t a=(int32_t)((uint32_t)(p[1]>>1)-(uint32_t)(p[2]>>1)-(uint32_t)p[2]+(uint32_t)p[1]+(uint32_t)(p[3]>>1)+(uint32_t)half);
 int32_t b=(int32_t)((uint32_t)p[0]-2u*(uint32_t)p[1]+2u*(uint32_t)p[2]-(uint32_t)(p[1]>>1)-(uint32_t)(p[3]>>1));
 int32_t c=(int32_t)((uint32_t)(p[2]>>1)+(uint32_t)half);
 int32_t v=(int32_t)((uint32_t)(((int64_t)a*t)>>16)+(uint32_t)b);
 v=(int32_t)((uint32_t)(((int64_t)v*t)>>16)+(uint32_t)c);
 return (int32_t)((uint32_t)(((int64_t)v*t)>>16)+(uint32_t)p[1]);
}
static inline int tr4_camera_start(Tr4TitleCamera *c,const Tr4FlyRecord *r,int count,int sequence){
 int first=-1,last=-1;
 for(int i=0;i<count;i++)if(r[i].sequence==sequence){if(first<0)first=i;last=i;}
 if(first<0 || last-first<2 || !(r[first].flags&1))return 0;
 c->sequence=sequence;c->first=first;c->last=last;c->current=first+1;c->progress=0;c->pending=0;c->return_span=0;
 c->knots[0]=c->knots[1]=first;c->knots[2]=first+1;c->knots[3]=first+2;
 return 1;
}
/* One original 30 Hz camera tick. Title sequences use fixed four-knot spans. */
static inline void tr4_camera_tick(Tr4TitleCamera *c,const Tr4FlyRecord *r){
 for(int channel=0;channel<9;channel++){
  int32_t p[4];
  for(int k=0;k<4;k++){
   const Tr4FlyRecord *v=c->knots[k]<0?&c->returning:r+c->knots[k];
   p[k]=channel<3?v->eye[channel]:channel<6?v->target[channel-3]:channel==6?v->fov:channel==7?v->roll:v->speed;
   if(c->knots[k]==-3 && channel==8)p[k]>>=1;
  }
  c->view[channel]=tr4_spline((unsigned)c->progress,p);
 }
 c->ticks++;c->progress+=c->view[8];
 if(c->progress>65536-c->view[8]){
  c->pending=(r[c->current].flags&0x4000)!=0;c->progress=0;
  int index=c->current-1;
  for(int k=0;k<4;k++){c->knots[k]=index;if(index<c->last)index++;}
  if(c->current<c->last)c->current++;
  else if(!c->return_span){
   c->return_span=1;memcpy(c->returning.eye,c->view,12);memcpy(c->returning.target,c->view+3,12);
   c->returning.fov=(int16_t)c->view[6];c->returning.roll=0;c->returning.speed=r[c->last].speed;
   c->knots[0]=c->last-1;c->knots[1]=c->last;c->knots[2]=-2;c->knots[3]=-3;
  }
 }
}
#endif
