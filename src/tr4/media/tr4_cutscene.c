#include <string.h>
/* Root CUTSEQ.PAK loader 46cd20/46ce30, channel setup 46ad70, and
   frame/delta readers 46ae80, 46afa0 and 46b0d0. */
#include "tr4_cutscene.h"
static uint16_t cut_u16(const uint8_t *p){return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t cut_u32(const uint8_t *p){return cut_u16(p)|(uint32_t)cut_u16(p+2)<<16;}

static int cut_track_open(TrCutTrack *track,const uint8_t *record,size_t bytes,uint32_t offset,int count){
 if(count<1||count>32||offset>bytes||(size_t)count*14>bytes-offset)return 0;
 size_t cursor=offset+(size_t)count*14;
 track->count=count;
 for(int j=0;j<count;j++){
  const uint8_t *header=record+offset+j*14;
  unsigned widths=cut_u16(header+6);
  for(int k=0;k<3;k++){
   TrCutAxis *axis=&track->nodes[j].axis[k];
   track->nodes[j].value[k]=(int16_t)cut_u16(header+k*2);
   axis->width=(uint8_t)((widths>>(10-k*5))&15);
   axis->words=cut_u16(header+8+k*2);
   if(!axis->width||axis->words>INT16_MAX)return 0;
   size_t packed=(size_t)axis->width*axis->words/8+4;
   if(packed>bytes-cursor)return 0;
   axis->packed=record+cursor;axis->readable=bytes-cursor;cursor+=packed;
  }
 }
 return 1;
}
int tr_cut_open_record(TrCutClip *clip,const uint8_t *archive,size_t bytes,int id,int last){
 if(!clip||!archive||id<1||id>last||id>63||bytes<(size_t)(id+1)*8||memcmp(archive,"(C) DEL!",8))return 0;
 size_t start=cut_u32(archive+id*8),length=cut_u32(archive+id*8+4);
 if(start>bytes||length>bytes-start||length<24)return 0;
 const uint8_t *rec=archive+start;
 memset(clip,0,sizeof *clip);clip->id=id;clip->actor_count=cut_u16(rec);clip->frames=cut_u16(rec+2);
 if(!clip->frames||clip->actor_count<1||clip->actor_count>10||length<24u+8u*(unsigned)clip->actor_count)return 0;
 for(int k=0;k<3;k++)clip->origin[k]=(int32_t)cut_u32(rec+4+k*4);
 clip->audio=(int32_t)cut_u32(rec+16);
 if(!cut_track_open(&clip->camera,rec,bytes-start,cut_u32(rec+20),2))return 0;
 for(int j=0;j<clip->actor_count;j++){
  const uint8_t *entry=rec+24+j*8;
  TrCutTrack *actor=&clip->actors[j];actor->object=(int16_t)cut_u16(entry+4);
  /* Chronicles can leave the normal player slot explicitly empty.
     Keep its index so the remaining actor masks still line up. */
  if(last>31 && actor->object==-1 && cut_u32(entry)==UINT32_MAX)continue;
  if(!cut_track_open(actor,rec,bytes-start,cut_u32(entry),1+(int16_t)cut_u16(entry+6)))return 0;
 }
 return 1;
}
int tr_cut_open(TrCutClip *clip,const uint8_t *archive,size_t bytes,int id){
 return tr_cut_open_record(clip,archive,bytes,id,31);
}
static int cut_word(TrCutAxis *axis,int *out){
 unsigned bit=(unsigned)axis->index*axis->width;
 if(bit/8+4>axis->readable)return 0;
 axis->index++;
 unsigned range=1u<<axis->width;
 int value=(int)((cut_u32(axis->packed+bit/8)>>(bit&7))&(range-1));
 *out=value&(int)(range/2)?value-(int)range:value;
 return 1;
}
static int cut_delta(TrCutAxis *axis,int *out){
 if(!axis->remaining){
  int control;if(!cut_word(axis,&control))return 0;
  axis->literal=(control&32)!=0;
  if(axis->literal){axis->remaining=(uint16_t)(control&15);if(!axis->remaining)axis->remaining=16;}
  else{
   int count=control&7,value;
   if(control&16){int low;if(!cut_word(axis,&low))return 0;count=(count<<5)|(low&31);}
   if(!cut_word(axis,&value))return 0;
   axis->remaining=(uint16_t)count;axis->repeated=(int16_t)value;
  }
 }
 if(axis->literal){if(!cut_word(axis,out))return 0;}
 else *out=axis->repeated;
 axis->remaining--;
 return 1;
}
static int cut_track_step(TrCutTrack *track,unsigned mask){
 for(int j=0;j<track->count;j++)for(int k=0;k<3;k++){
  TrCutNode *node=&track->nodes[j];int delta;
  if(!cut_delta(&node->axis[k],&delta))return 0;
  unsigned sum=(uint16_t)node->value[k]+(uint16_t)delta;
  node->value[k]=(int16_t)(j?sum&mask:sum);
 }
 return 1;
}
static int cut_step_nodes(TrCutClip *clip){
 if(!cut_track_step(&clip->camera,0xffff))return 0;
 for(int j=0;j<clip->actor_count;j++)if(!cut_track_step(&clip->actors[j],0x3ff))return 0;
 return 1;
}
int tr_cut_advance(TrCutClip *clip){
 if(clip->frame+1>=clip->frames||!cut_step_nodes(clip))return 0;
 clip->frame++;return 1;
}
int tr_cut_extra_step(TrCutClip *clip){return cut_step_nodes(clip);}
