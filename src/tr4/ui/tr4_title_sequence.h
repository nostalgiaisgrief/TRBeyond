#ifndef TR4_TITLE_SEQUENCE_H
#define TR4_TITLE_SEQUENCE_H
#include "tr4_title_camera.h"
#include "../media/tr4_cutscene.h"
#include "tr4_title_geometry.h"
typedef struct Tr4TitleSequence {
 Tr4TitleCamera camera;
 TrCutClip clip;
 const Tr4FlyRecord *records;
 const uint32_t *events;
 const uint8_t *archive;
 size_t archive_bytes;
 int count,request,phase,next_frame,fade,target_fade,fade_done,return_fade,failed;
 int32_t view[9];
 const Tr4Geometry *geometry;
 Tr4CameraPoint anchor;
 int anchor_yaw;
} Tr4TitleSequence;
static inline void tr4_sequence_tick(Tr4TitleSequence *s){
 /* 46a6d0 schedules the cutscene before the 449410 simulation step. */
 if(s->request && !s->phase){s->phase=1;s->target_fade=255;s->fade_done=0;}
 else if(s->phase==1 && s->fade_done){
  if(!tr_cut_open(&s->clip,s->archive,s->archive_bytes,s->request)){s->failed=1;return;}
  if(s->geometry){
   int room=tr4_geo_find_room(s->geometry,s->clip.origin[0],s->clip.origin[1],s->clip.origin[2]);
   if(room<0){s->failed=1;return;}
   s->anchor=(Tr4CameraPoint){s->clip.origin[0],s->clip.origin[1],s->clip.origin[2],room};s->anchor_yaw=0;
  }
  s->phase=2;s->next_frame=0;s->fade=255;s->target_fade=0;s->fade_done=0;
 }else if(s->phase==3){s->phase=4;s->fade=0;s->target_fade=255;s->fade_done=0;s->return_fade=1;}
 else if(s->phase==4 && s->fade_done){
  int next=s->request==28?2:s->request==29?3:1;
  if(!tr4_camera_start(&s->camera,s->records,s->count,next)){s->failed=1;return;}
  s->phase=0;s->request=0;s->fade_done=0;
 }
 if(s->phase>=2){
  if(s->next_frame>0){
   int ok=s->next_frame<s->clip.frames?tr_cut_advance(&s->clip):tr_cut_extra_step(&s->clip);
   if(!ok){s->failed=1;return;}
  }
  for(int k=0;k<3;k++){
   s->view[k]=s->clip.origin[k]+2*s->clip.camera.nodes[1].value[k];
   s->view[k+3]=s->clip.origin[k]+2*s->clip.camera.nodes[0].value[k];
  }
  s->view[6]=0x2ce0;s->view[7]=0;
  if(s->next_frame<s->clip.frames)s->next_frame++;
  if(s->phase==2 && s->next_frame>s->clip.frames-8)s->phase=3;
 }else{
  int pending=s->camera.pending,index=s->camera.knots[1];s->camera.pending=0;
  int returning=s->camera.return_span;
  tr4_camera_tick(&s->camera,s->records);
  if(!returning&&s->camera.return_span&&s->geometry){
   Tr4CameraPoint eye,aim;
   if(!tr4_geo_return(s->geometry,s->anchor,s->anchor_yaw,s->camera.view,&eye,&aim)){s->failed=1;return;}
   int32_t position[3]={eye.x,eye.y,eye.z},target[3]={aim.x,aim.y,aim.z};
   memcpy(s->camera.returning.eye,position,sizeof position);memcpy(s->camera.returning.target,target,sizeof target);
  }
  memcpy(s->view,s->camera.view,sizeof s->view);
  if(pending && !s->request && index>=0 && index<s->count)s->request=(int)s->events[index];
 }
 /* 439e40, per simulation tick rather than per rendered frame. */
 if(s->target_fade==255){
  if(s->fade==255){s->fade_done=1;if(s->return_fade){s->target_fade=0;s->return_fade=0;}}
  else{s->fade+=16;if(s->fade>255)s->fade=255;}
 }else if(s->fade>0){s->fade-=16;if(s->fade<0)s->fade=0;}
}
#endif
