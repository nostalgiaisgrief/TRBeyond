/* Root CUTSEQ.PAK loader 46cd20/46ce30, channel setup 46ad70, and
   frame/delta readers 46ae80, 46afa0 and 46b0d0. */
#include "tr4_game_cutscene.h"
static uint16_t cut_u16(const uint8_t *p){return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t cut_u32(const uint8_t *p){return cut_u16(p)|(uint32_t)cut_u16(p+2)<<16;}

static int cut_track_open(Tr4GCutTrack *track,const uint8_t *record,size_t bytes,uint32_t offset,int count){
 if(count<1||count>32||offset>bytes||(size_t)count*14>bytes-offset)return 0;
 size_t cursor=offset+(size_t)count*14;
 track->count=count;
 for(int j=0;j<count;j++){
  const uint8_t *header=record+offset+j*14;
  unsigned widths=cut_u16(header+6);
  for(int k=0;k<3;k++){
   Tr4GCutAxis *axis=&track->nodes[j].axis[k];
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
int tr4g_cut_open(Tr4GCutClip *clip,const uint8_t *archive,size_t bytes,int id){
 if(!clip||!archive||id<1||id>30||bytes<31*8||memcmp(archive,"(C) DEL!",8))return 0;
 size_t start=cut_u32(archive+id*8),length=cut_u32(archive+id*8+4);
 if(start>bytes||length>bytes-start||length<24)return 0;
 const uint8_t *rec=archive+start;
 memset(clip,0,sizeof *clip);clip->id=id;clip->actor_count=cut_u16(rec);clip->frames=cut_u16(rec+2);
 if(!clip->frames||clip->actor_count<1||clip->actor_count>10||length<24u+8u*(unsigned)clip->actor_count)return 0;
 for(int k=0;k<3;k++)clip->origin[k]=(int32_t)cut_u32(rec+4+k*4);
 clip->audio=(int32_t)cut_u32(rec+16);
 if(!cut_track_open(&clip->camera,rec,length,cut_u32(rec+20),2))return 0;
 for(int j=0;j<clip->actor_count;j++){
  const uint8_t *entry=rec+24+j*8;
  Tr4GCutTrack *actor=&clip->actors[j];actor->object=(int16_t)cut_u16(entry+4);
  if(!cut_track_open(actor,rec,length,cut_u32(entry),1+(int16_t)cut_u16(entry+6)))return 0;
 }
 return 1;
}
static int cut_word(Tr4GCutAxis *axis,int *out){
 unsigned bit=(unsigned)axis->index*axis->width;
 if(bit/8+4>axis->readable)return 0;
 axis->index++;
 unsigned range=1u<<axis->width;
 int value=(int)((cut_u32(axis->packed+bit/8)>>(bit&7))&(range-1));
 *out=value&(int)(range/2)?value-(int)range:value;
 return 1;
}
static int cut_delta(Tr4GCutAxis *axis,int *out){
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
static int cut_track_step(Tr4GCutTrack *track,unsigned mask){
 for(int j=0;j<track->count;j++)for(int k=0;k<3;k++){
  Tr4GCutNode *node=&track->nodes[j];int delta;
  if(!cut_delta(&node->axis[k],&delta))return 0;
  unsigned sum=(uint16_t)node->value[k]+(uint16_t)delta;
  node->value[k]=(int16_t)(j?sum&mask:sum);
 }
 return 1;
}
static int cut_step_nodes(Tr4GCutClip *clip){
 if(!cut_track_step(&clip->camera,0xffff))return 0;
 for(int j=0;j<clip->actor_count;j++)if(!cut_track_step(&clip->actors[j],0x3ff))return 0;
 return 1;
}
int tr4g_cut_advance(Tr4GCutClip *clip){
 if(clip->frame+1>=clip->frames||!cut_step_nodes(clip))return 0;
 clip->frame++;return 1;
}
int tr4g_cut_bind(Tr4GWorld *w,const uint8_t *archive,size_t bytes){
 if(!archive||bytes<31*8||memcmp(archive,"(C) DEL!",8))return 0;
 if(!w->cut){w->cut=calloc(1,sizeof *w->cut);if(!w->cut)return 0;}
 w->cut->archive=archive;w->cut->archive_bytes=bytes;return 1;
}
int tr4g_cut_request(Tr4GWorld *w,int id){
 Tr4GCutFlow *cut=w->cut;
 if(!cut||cut->phase||!(((id==7||id==8)&&w->script_level==2)||(id==14&&w->script_level==4)||(id==1&&w->script_level==28)||(id==21&&w->script_level==15)||(id==23&&w->script_level==37)||(id==27&&w->script_level==38)))return 0;
 if(!tr4g_cut_open(&cut->clip,cut->archive,cut->archive_bytes,id))return 0;
 cut->phase=1;cut->fade=0;cut->target_fade=255;cut->fade_done=0;cut->return_fade=0;cut->target_bars=28;
 return 1;
}
/* 45ed8f excludes alternate room IDs from the spatial index. 44c9c0
   records the first bounding room before testing its floor or ceiling. */
int tr4g_cut_room(const Tr4GWorld *w,int x,int y,int z,int previous){
 if(x<0||z<0||x>=108*1024||z>=108*1024)return previous;
 int cell_x=(x>>12)*4,cell_z=(z>>12)*4;
 for(unsigned j=0;j<w->nr;j++){
  const Tr4GRoom *r=&w->rooms[j];
  /* 45ee33 admits a room to this four-sector grid cell only if an
     interior sector overlaps it. The subsequent bounds test is inclusive. */
  int sx=r->x>>10,sz=r->z>>10;
  if(cell_x>=sx+r->nx-1||cell_z>=sz+r->nz-1||cell_x+3<sx+1||cell_z+3<sz+1)continue;
  if(!w->alternate_room[j]&&y>=r->top&&y<=r->bottom&&x>=r->x+1024&&x<=r->x+(r->nx-1)*1024&&z>=r->z+1024&&z<=r->z+(r->nz-1)*1024)return (int)j;
 }
 return previous;
}
static void cut_place(Tr4GWorld *w,Tr4GPlayer *p,int x,int y,int z,int yaw){
 p->x=x;p->y=y;p->z=z;p->pitch=p->roll=0;p->yaw=(int16_t)yaw;
 p->room=(int16_t)tr4g_cut_room(w,x,y,z,p->room);
 p->gun_status=0;p->speed=p->fall=0;p->gravity=p->moving=0;set_animation(w,p,11);
}
static void cut_start_frames(Tr4GWorld *w,Tr4GPlayer *p,int chained){
 Tr4GCutFlow *cut=w->cut;Tr4GCutClip *clip=&cut->clip;
 cut->phase=2;cut->next_frame=0;w->cut_played|=1u<<clip->id;
 if(!chained){cut->old_camera=w->camera_script.type;cut->fade=255;cut->target_fade=0;cut->fade_done=0;}
 w->camera_script.type=4;
 cut_place(w,p,clip->origin[0],clip->origin[1],clip->origin[2],0);
 cut->camera_room=p->room;
 if(clip->id==7||clip->id==8)for(unsigned j=0;j<w->nitems;j++){
  Tr4GItem *i=w->items+j;if(i->object==431||i->object==39){i->status=3;i->hidden=1;if(i->object==39)i->active=0;}
 }
 if(clip->id==27){
  memset(w->inventory+252,0,6*sizeof *w->inventory);
  for(unsigned j=0;j<w->nitems;j++)if(w->items[j].object==433){w->items[j].flags&=~0x3e00;break;}
 }
 if(clip->id==21)for(unsigned j=0;j<w->nitems;j++)if(w->items[j].object==445){w->items[j].status=3;w->items[j].hidden=1;}
 w->tutorial.stop_track=1;w->tutorial.play_track=chained&&clip->id!=9?-1:clip->audio;w->tutorial.play_loop=0;
}
static int cut_speaking(const int16_t *ranges,int frame){for(;*ranges!=-1;ranges+=2)if(frame>=ranges[0]&&frame<=ranges[1])return 1;return 0;}
static void cut_race_speech(Tr4GWorld *w){
 /* Original 46d1f0/46d270, with inclusive ranges at 4b0350..4b03c0. */
 static const int16_t l7[]={675,877,-1},v7[]={396,654,-1},l8[]={592,688,-1},v8[]={160,273,323,446,-1};
 static const int16_t l9[]={149,276,297,348,844,957,1180,1217,1249,1277,2231,2251,2714,2786,3019,3037,-1};
 static const int16_t v9[]={12,24,30,145,361,528,539,556,564,577,581,765,781,839,985,1136,1921,2084,2464,2645,-1};
 Tr4GCutFlow *c=w->cut;int id=c->clip.id;if(id<7||id>9)return;
 int frame=c->next_frame;c->lara_talk_toggle^=1;
 if(!cut_speaking(id==7?l7:id==8?l8:l9,frame))c->lara_mouth=0;
 else if(!c->lara_talk_toggle)c->lara_mouth=17+(guide_random(w)&3);
 int mouth=21+(guide_random(w)&1);
 if(!cut_speaking(id==7?v7:id==8?v8:v9,frame))c->guide_mouth=0;
 else if(!c->guide_talk_toggle){c->guide_mouth=mouth;if((guide_random(w)&7)>=6)c->guide_mouth=0;}
 c->guide_talk_toggle^=1;
}
void tr4g_cut_flow_tick(Tr4GWorld *w,Tr4GPlayer *p){
 Tr4GCutFlow *cut=w->cut;if(!cut)return;
 if(cut->phase==1&&cut->fade_done)cut_start_frames(w,p,0);
 else if(cut->phase==3){cut->phase=4;cut->fade=0;cut->target_fade=255;cut->fade_done=0;cut->return_fade=1;}
 else if(cut->phase==4&&cut->fade_done){
  if((cut->clip.id==7||cut->clip.id==8)&&tr4g_cut_open(&cut->clip,cut->archive,cut->archive_bytes,9)){
   cut_start_frames(w,p,1); /* Original 46ab91 chains either race result to clip 9. */
  }else if(cut->clip.id==1&&tr4g_cut_open(&cut->clip,cut->archive,cut->archive_bytes,2)){
   tr4g_flip(w,0);w->inventory[175]=0;cut_start_frames(w,p,1);
  }else{
   if(cut->clip.id==9){w->next_level=3;w->next_level_timer=0;cut->phase=cut->fade=cut->target_fade=cut->fade_done=cut->return_fade=0;return;}
   if(cut->clip.id==14){cut_place(w,p,0x6a92,0x100,0x10076,0);tr4g_flip(w,1);w->inventory[252]=1;} /* 46bf10 */
   if(cut->clip.id==21)cut_place(w,p,0x81ff,-4352,0x9ef9,0x5557);
   if(cut->clip.id==23){
    cut_place(w,p,0x4444,0x7500,0x3e00,-16135);memset(w->inventory+253,0,5*sizeof *w->inventory);
    w->next_level=38;w->next_level_timer=0;
    cut->phase=cut->fade=cut->target_fade=cut->fade_done=cut->return_fade=0;return;
   }
   if(cut->clip.id==27){
    cut_place(w,p,0x4a26,0x4700,0x3de1,-16184);tr4g_flip(w,8);
    for(unsigned j=0;j<w->nitems;j++){
     Tr4GItem *i=&w->items[j];if(i->object==435){i->status=1;i->hidden=0;}
     if(i->object==45){i->status=3;i->hidden=1;i->active=0;free(i->guide.nav.nodes);i->guide.nav.nodes=NULL;}
    }
   }
   w->camera_script.type=cut->old_camera;cut->phase=0;cut->target_bars=0;
   w->tutorial.stop_track=1;w->tutorial.play_loop=1;w->tutorial.play_track=w->tutorial.ambient_track;
  }
 }
 if(cut->phase>=2){
  cut_race_speech(w);
  if(cut->clip.id==14&&cut->next_frame==393)for(unsigned j=0;j<w->nitems;j++)if(w->items[j].object==344){w->items[j].flags|=0x20;w->items[j].aux[0]=1;break;} /* 46bf40 */
  if(cut->next_frame>cut->clip.frame&&cut->next_frame<cut->clip.frames)tr4g_cut_advance(&cut->clip);
  /* 46ad5a clamps the frame counter while 46ae80 continues consuming
     deltas during the closing fade. Keep reads inside the supplied record. */
  else if(cut->next_frame>=cut->clip.frames)cut_step_nodes(&cut->clip);
  const int16_t *eye=cut->clip.camera.nodes[1].value;const int *origin=cut->clip.origin;
  cut->camera_room=tr4g_cut_room(w,origin[0]+2*eye[0],origin[1]+2*eye[1],origin[2]+2*eye[2],cut->camera_room);
  if(cut->next_frame<cut->clip.frames)cut->next_frame++;
  if(cut->phase==2&&cut->next_frame>cut->clip.frames-8)cut->phase=3;
 }
 if(cut->target_fade==255){
  if(cut->fade==255){cut->fade_done=1;if(cut->return_fade){cut->target_fade=0;cut->return_fade=0;}}
  else cut->fade=clamp(cut->fade+16,0,255);
 }else if(cut->fade>0)cut->fade=clamp(cut->fade-16,0,255);
 if(cut->bars<cut->target_bars)cut->bars++;else if(cut->bars>cut->target_bars)cut->bars--;
}

