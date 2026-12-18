/* Spline 460320. The first negative half coefficient uses NOT followed by
   an arithmetic shift, which affects the low bits even on constant tracks. */
int32_t tr4g_fly_spline(unsigned progress,const int32_t *knots,int count){
 if(count<4||count>32||progress>65536)return 0;
 unsigned spans=(unsigned)count-3,scaled=progress*spans;
 unsigned segment=scaled>>16;if(segment>=spans)segment=spans-1;
 int t=(int)(scaled-(segment<<16));
 const int32_t *p=knots+segment;
 int32_t negative_half=(~p[0])>>1;
 int32_t cubic=(int32_t)((uint32_t)(p[1]>>1)-(uint32_t)(p[2]>>1)-(uint32_t)p[2]+(uint32_t)p[1]+(uint32_t)(p[3]>>1)+(uint32_t)negative_half);
 int32_t quadratic=(int32_t)((uint32_t)p[0]-2u*(uint32_t)p[1]+2u*(uint32_t)p[2]-(uint32_t)(p[1]>>1)-(uint32_t)(p[3]>>1));
 int32_t linear=(int32_t)((uint32_t)(p[2]>>1)+(uint32_t)negative_half);
 int32_t value=(int32_t)((uint32_t)(((int64_t)cubic*t)>>16)+(uint32_t)quadratic);
 value=(int32_t)((uint32_t)(((int64_t)value*t)>>16)+(uint32_t)linear);
 return (int32_t)((uint32_t)(((int64_t)value*t)>>16)+(uint32_t)p[1]);
}
void tr4g_fly_trigger(Tr4GWorld *w,const Tr4GPlayer *p,unsigned sequence,unsigned param,int type,int key){
 if(sequence>=8||sequence>=w->nfly_cameras||key==1)return;
 Tr4GFlyby *fly=&w->fly;
 if(type==6||type==9||type==11){fly->active=0;return;}
 if((w->fly_cameras[sequence].flags&0x8000)||(fly->once&(1u<<sequence)))return;
 int first=-1,last=-1;
 for(unsigned j=0;j<w->nfly_cameras;j++)if(w->fly_cameras[j].sequence==sequence){if(first<0)first=(int)j;last=(int)j;}
 if(first<0||last<=first)return;
 int tracking=w->fly_cameras[first].flags&8;
 if(tracking&&last-first+3>32)return;
 for(int j=first;j<=last;j++)if(w->fly_cameras[j].flags&~(tracking?8:0x4fe1))return;
 if(param&0x100)fly->once|=1u<<sequence;
 if(fly->active)return;
 fly->active=1;
 if(fly->track_repeat&&fly->sequence==(int)sequence){fly->track_repeat=0;return;}
 fly->track_repeat=fly->track_look=0;
 memcpy(fly->saved_eye,fly->eye,sizeof fly->eye);memcpy(fly->saved_target,fly->target,sizeof fly->target);
 fly->saved_fov=fly->fov;fly->health=p->health;fly->air=p->air;
 fly->first=first;fly->last=last;fly->current=first+1;fly->sequence=(int)sequence;fly->progress=fly->hold=0;
 fly->knots[0]=first;fly->knots[1]=first;fly->knots[2]=first+1;fly->knots[3]=first+2>last?first:first+2;
 if(!(w->fly_cameras[first].flags&1)){
  fly->current=first;fly->knots[0]=fly->knots[1]=-1;fly->knots[2]=first;fly->knots[3]=first+1;
 }
 fly->restored=0;fly->locked=(w->fly_cameras[first].flags&0x400)!=0;
 fly->trigger_pending=(w->fly_cameras[first].flags&0x4000)!=0;
 if(fly->locked)fly->target_bars=16;
}
/* 460dea searches eight successively narrower sections of the track. The
   original compares integer distances and keeps the last sample on a tie. */
static int fly_track_progress(const int32_t knots[9][32],int count,int progress,const Tr4GPlayer *p){
 int best=0,start=0,step=8192;
 for(int pass=0;pass<8;pass++){
  int nearest=65536;
  for(int k=0,t=start;k<8&&t<=65536;k++,t+=step){
   uint32_t dx=(uint32_t)tr4g_fly_spline(t,knots[0],count)-(uint32_t)p->x;
   uint32_t dy=(uint32_t)tr4g_fly_spline(t,knots[1],count)-(uint32_t)p->y;
   uint32_t dz=(uint32_t)tr4g_fly_spline(t,knots[2],count)-(uint32_t)p->z;
   int32_t squared=(int32_t)(dx*dx+dy*dy+dz*dz);
   int distance=squared>0?(int)sqrt((double)squared):0;
   if(distance<=nearest){nearest=distance;best=t;}
  }
  step>>=1;start=best-2*(step&~1);if(start<0)start=0;
 }
 return progress+((best-progress)>>5);
}
/* 461ca0 dispatches a heavy floor trigger at the sampled camera position. */
static void fly_floor_trigger(Tr4GWorld *w,Tr4GPlayer *p){
 Tr4GFlyby *fly=&w->fly;
 if(!fly->trigger_pending)return;
 unsigned record=floor_record_at(w,fly->eye[3],fly->eye[0],fly->eye[1],fly->eye[2]);
 int type=w->camera_script.type;w->camera_script.type=5;
 tr4g_heavy_trigger(w,p,record,0);
 w->camera_script.type=type;fly->trigger_pending=0;
}
static void fly_finish(Tr4GWorld *w){
 Tr4GFlyby *fly=&w->fly;
 fly->active=fly->locked=0;fly->restored=1;fly->target_bars=0;
 if(w->fly_cameras[fly->first].flags&0x40){
  memcpy(fly->eye,fly->saved_eye,sizeof fly->eye);memcpy(fly->target,fly->saved_target,sizeof fly->target);
 }
 fly->fov=fly->saved_fov;fly->roll=0;w->camera_script.type=0;w->camera_script.speed=1;
}
/* 4616a6..4619c0 takes one chase sample and builds a final span. The
   second copy of the destination has half the authored end speed. */
static void fly_begin_return(Tr4GWorld *w,const Tr4GPlayer *p){
 Tr4GFlyby *fly=&w->fly;Tr4GCamera chase={.position={fly->eye[0],fly->eye[1],fly->eye[2],fly->eye[3]}};
 camera_chase_tick(w,p,&chase,1,1);
 fly->return_view=(Tr4GFlyCamera){.eye={chase.position.x,chase.position.y,chase.position.z},
  .target={chase.target.x,chase.target.y,chase.target.z},.fov=(int16_t)fly->fov,.speed=w->fly_cameras[fly->last].speed};
 fly->current=fly->last;fly->knots[0]=fly->last-1;fly->knots[1]=fly->last;
 fly->knots[2]=-2;fly->knots[3]=-3;
}
void tr4g_fly_tick(Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 Tr4GFlyby *fly=&w->fly;
 if(fly->active){
  if(fly->locked){p->health=(int16_t)fly->health;p->air=(int16_t)fly->air;}
  const Tr4GFlyCamera *first=&w->fly_cameras[fly->first],*current=&w->fly_cameras[fly->current];
  Tr4GFlyCamera entry={.fov=(int16_t)fly->saved_fov,.speed=first->speed};
  memcpy(entry.eye,fly->saved_eye,sizeof entry.eye);memcpy(entry.target,fly->saved_target,sizeof entry.target);
  int tracking=first->flags&8,count=tracking?fly->last-fly->first+3:4;
  int32_t point[9],knots[9][32];
  for(int channel=0;channel<9;channel++){
   for(int k=0;k<count;k++){
    int index=tracking?clamp(fly->first+k-1,fly->first,fly->last):fly->knots[k];
    const Tr4GFlyCamera *c=index>=0?&w->fly_cameras[index]:index==-1?&entry:&fly->return_view;
    if(channel<3)knots[channel][k]=c->eye[channel];
    else if(channel<6)knots[channel][k]=c->target[channel-3];
    else knots[channel][k]=channel==6?c->fov:channel==7?c->roll:c->speed;
    if(index==-3&&channel==8)knots[channel][k]>>=1;
   }
   point[channel]=tr4g_fly_spline((unsigned)fly->progress,knots[channel],count);
  }
  int speed=point[8];
  if(tracking)fly->progress=fly_track_progress(knots,count,fly->progress,p);
  else if(!fly->hold)fly->progress+=speed;
  fly->track_look=tracking&&(input&512);
  if(fly->track_look)return;
  if((input&512)&&!(first->flags&0x200)){
   /* 460fb1 releases the view at its current position. CalculateCamera
      then runs on this tick, starting from the last flyby sample. */
   fly->active=fly->locked=0;fly->restored=0;fly->target_bars=0;
   fly->trigger_pending=0;
   fly->roll=0;fly->fov=fly->saved_fov;w->camera_script.speed=1;
  }
  else{
   memcpy(fly->eye,point,3*sizeof(int));memcpy(fly->target,point+3,3*sizeof(int));fly->fov=point[6];fly->roll=point[7];
   if(first->flags&0x28){fly->target[0]=p->x;fly->target[1]=p->y;fly->target[2]=p->z;}
   int x=point[0],y=point[1],z=point[2],room=tr4g_cut_room(w,x,y,z,-1);
   Tr4GQuery q=tr4g_query(w,room>=0?room:current->room,x,y,z);
   if(room<0||!q.valid||y<q.ceiling||y>q.floor)room=tr4g_query(w,current->room,x,y,z).room;
   fly->eye[3]=room;
   fly_floor_trigger(w,p);
   if(tracking)fly->track_repeat=1;
   else if(fly->progress>65536-speed){
    if(current->flags&0x4000)fly->trigger_pending=1;
    if(current->flags&0x100){if(fly->hold)fly->hold--;else fly->hold=current->timer>>4;}
    if(!fly->hold){
     int returning=fly->knots[3]==-3;
     fly->progress=0;
     if(current->flags&0x800)fly->locked=0;
     if(current->flags&0x400){fly->locked=1;fly->target_bars=16;}
     int index=fly->current==fly->first?fly->last:fly->current-1,k=0;
     if(fly->current==fly->first&&fly->knots[1]<0){index=fly->first;fly->knots[k++]=-1;}
     if(current->flags&0x80){index=fly->first+(current->timer&15);if(index>fly->last)index=fly->last;fly->current=index;fly->knots[k++]=index;}
     for(;k<4;k++){fly->knots[k]=index;if(index<fly->last)index++;}
     if(++fly->current>fly->last){
      if(!(first->flags&0x40)&&!returning)fly_begin_return(w,p);
      else{fly_floor_trigger(w,p);fly_finish(w);}
     }
    }
   }
  }
 }
 if(fly->bars<fly->target_bars)fly->bars++;else if(fly->bars>fly->target_bars)fly->bars--;
}
