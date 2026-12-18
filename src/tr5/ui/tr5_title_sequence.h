#ifndef TR5_TITLE_SEQUENCE_H
#define TR5_TITLE_SEQUENCE_H
#include "../../tr4/ui/tr4_title_camera.h"
#include "../../tr4/media/tr4_cutscene.h"
typedef struct Tr5TitleSequence {
 Tr4TitleCamera camera;
 TrCutClip clip;
 const Tr4FlyRecord *records;
 const uint32_t *events;
 const uint8_t *archive;
 size_t archive_bytes;
 int count,request,phase,next_frame,fade,target_fade,fade_done,return_fade,failed;
 int32_t view[9];
} Tr5TitleSequence;
static inline void tr5_cut_view(const TrCutClip *c,int32_t *view){
 for(int k=0;k<3;k++){
  view[k]=c->origin[k]+2*c->camera.nodes[1].value[k];
  view[k+3]=c->origin[k]+2*c->camera.nodes[0].value[k];
 }
 /* 41c650 selects quadrant 1; 421480 rotates both camera nodes. */
 if(c->id==31)for(int k=0;k<6;k+=3){
  int32_t x=view[k]-c->origin[0],z=view[k+2]-c->origin[2];
  view[k]=c->origin[0]+z;view[k+2]=c->origin[2]-x;
 }
 view[6]=0x2ce0;view[7]=0;
}
static inline void tr5_sequence_tick(Tr5TitleSequence *s){
 /* Chronicles title cutscenes 28..31 return through 41bd40/41c0f0/41c610/41c850. */
 if(s->request && !s->phase){s->phase=1;s->target_fade=255;s->fade_done=0;}
 else if(s->phase==1 && s->fade_done){
  if(!tr_cut_open(&s->clip,s->archive,s->archive_bytes,s->request)){s->failed=1;return;}
  s->phase=2;s->next_frame=0;s->fade=255;s->target_fade=0;s->fade_done=0;
 }else if(s->phase==3){s->phase=4;s->fade=0;s->target_fade=255;s->fade_done=0;s->return_fade=1;}
 else if(s->phase==4 && s->fade_done){
  int next=s->request==31?1:s->request-26;
  if(!tr4_camera_start(&s->camera,s->records,s->count,next)){s->failed=1;return;}
  s->phase=0;s->request=0;s->fade_done=0;
 }
 if(s->phase>=2){
  if(s->next_frame>0){
   int ok=s->next_frame<s->clip.frames?tr_cut_advance(&s->clip):tr_cut_extra_step(&s->clip);
   if(!ok){s->failed=1;return;}
  }
  tr5_cut_view(&s->clip,s->view);
  if(s->next_frame<s->clip.frames)s->next_frame++;
  if(s->phase==2 && s->next_frame>s->clip.frames-8)s->phase=3;
 }else{
  int pending=s->camera.pending,index=s->camera.knots[1];s->camera.pending=0;
  tr4_camera_tick(&s->camera,s->records);
  memcpy(s->view,s->camera.view,sizeof s->view);
  /* 47b749 clears the roll argument before the original view call. */
  s->view[7]=0;
  if(pending && !s->request && index>=0 && index<s->count)s->request=(int)s->events[index];
 }
 /* Fade state advances on simulation ticks. */
 if(s->target_fade==255){
  if(s->fade==255){s->fade_done=1;if(s->return_fade){s->target_fade=0;s->return_fade=0;}}
  else{s->fade+=16;if(s->fade>255)s->fade=255;}
 }else if(s->fade>0){s->fade-=16;if(s->fade<0)s->fade=0;}
}
#endif
