/* Retractable spikes: 453400, 415ec0, 415fd0; tables 4ad394..4ad3c4. */
static const int spike_horizontal[8]={0,0,512,0,0,0,-512,0};
static const int spike_vertical[8]={-1024,0,-512,0,0,0,-512,0};
static const int spike_extent[8]={1024,512,512,512,0,512,512,512};
/* Crumbling-platform contact and countdown, 413b80/413c20. */
int tr4g_crumble_contact(Tr4GWorld *w,Tr4GItem *i,const Tr4GPlayer *p){
 if(i->aux[0]||i->trigger||p->y!=i->pose.y||(p->x>>10)!=(i->pose.x>>10)||(p->z>>10)!=(i->pose.z>>10))return 0;
 tr4g_sound_emit(w,66,&i->pose,0);i->active=1;i->status=1;i->flags|=0x3e20;i->aux[0]=60;return 1;
}
int tr4g_crumble_step(Tr4GWorld *w,Tr4GItem *i){
 if(i->aux[0]<=1)return 1;
 i->pose.roll=(int16_t)((guide_random(w)&1023)-512);i->pose.pitch=(int16_t)((guide_random(w)&1023)-512);i->aux[0]--;return 0;
}
void tr4g_trap_start(Tr4GItem *i){
 if(i->object==150){i->aux[0]=(int16_t)i->pose.y;i->aux[1]=1;return;} /* 453340 */
 if(i->object==144){ /* 453170 */
  i->pose.y-=64;if(i->trigger==123)return;int shift=i->trigger==2?80:256;
  switch(i->pose.yaw){case 0:i->pose.z+=shift;break;case -32768:i->pose.z-=shift;break;case 16384:i->pose.x+=shift;break;case -16384:i->pose.x-=shift;break;}return;
 }
 if(i->object!=132)return;int angle=(i->trigger&7)*8192-32768,index=i->trigger&7;i->status=3;
 if(i->trigger&8){i->pose.pitch=(int16_t)angle;i->pose.yaw=16384;i->pose.z-=spike_horizontal[index];}else{i->pose.roll=(int16_t)angle;i->pose.x+=spike_horizontal[index];}
 i->pose.y+=spike_vertical[index];i->aux[0]=1024;i->aux[2]=0;
}
static int spike_contact(const Tr4GWorld *w,const Tr4GItem *i,const Tr4GPlayer *p){
 int index=i->trigger&7,x,z;if(i->trigger&8){x=(i->pose.x&~511)|512;z=((i->pose.z+spike_horizontal[index])&~511)|512;}else{x=((i->pose.x-spike_horizontal[index])&~511)|512;z=(i->pose.z&~511)|512;}
 int radius=(i->trigger&1)?556:480,y=i->pose.y+spike_extent[index];
 return p->y+frame_bound(w,p,2)<=y&&p->y+frame_bound(w,p,3)>=y-900&&p->x+frame_bound(w,p,0)<=x+radius&&p->x+frame_bound(w,p,1)>=x-radius&&p->z+frame_bound(w,p,4)<=z+radius&&p->z+frame_bound(w,p,5)>=z-radius;
}
void tr4g_trap_tick(Tr4GWorld *w,Tr4GItem *i,Tr4GPlayer *p){
 if(w->script_level==3&&i->object==134){ /* 415db0: activated pendulum never stops. */
  if(!i->active)return;tr4g_sound_emit(w,20,&i->pose,0);tr4g_sound_emit(w,12,&i->pose,0);
  int radius=mul_shift(tr4g_cos(w,i->trigger),4608,14);
  i->pose.x=i->aux[0]*256+mul_shift(tr4g_sin(w,i->pose.yaw),radius,14);
  i->pose.y=i->aux[1]*256-mul_shift(tr4g_sin(w,i->trigger),4608,14);
  i->pose.z=i->aux[2]*256+mul_shift(tr4g_cos(w,i->pose.yaw),radius,14);i->trigger=(int16_t)(i->trigger+170);
  i->pose.room=(int16_t)tr4g_query(w,i->pose.room,i->pose.x,i->pose.y,i->pose.z).room;tr4g_item_animate(w,i);return;
 }
 if((w->script_level==3||w->script_level==4)&&i->object==143&&i->trigger>=0){ /* 4142f0, nonnegative emitter. */
  if(!i->active||!tr4g_trigger_active(i))return;
  int red=(guide_random(w)&63)+192,green=(guide_random(w)&31)+96,radius=16-(guide_random(w)&1);
  if(w->nflames<32){Tr4GFlame *f=&w->flames[w->nflames++];memset(f,0,sizeof *f);f->x=i->pose.x;f->y=i->pose.y;f->z=i->pose.z;f->room=i->pose.room;f->size=1;f->type=2;f->red=red;f->green=green;f->radius=radius;}
  tr4g_sound_emit(w,150,&i->pose,0);
  int dx=i->pose.x-p->x,dy=i->pose.y-p->y,dz=i->pose.z-p->z;
  if(!w->horus_effects.burning&&abs(dx)<=600&&abs(dz)<=600&&abs(dy)<=3072&&dx*dx+dz*dz<512*512&&dy>=frame_bound(w,p,2)&&dy<=frame_bound(w,p,3)+100)w->horus_effects.burning=1;
  return;
 }
 if(w->script_level==3&&i->object==172){ /* 417100: staggered teeth. */
  if(!i->active)return;i->aux[0]=i->aux[1]=0;if(!tr4g_trigger_active(i))return;
  if(i->pose.state==2){
   if(i->aux[2]>1)i->aux[2]--;
   else if(i->aux[2]==1){i->pose.goal=1;i->aux[2]=0;}
   else if(!i->aux[2]&&i->trigger>0)i->aux[2]=(int16_t)i->trigger;
  }else{
   int frame=i->pose.frame-w->animations[i->pose.animation].base;
   if(frame&&frame<=6)i->aux[0]=i->aux[1]=-1;
   else if(frame>=7&&frame<=15)i->aux[0]=0x1c0;
   i->aux[3]=1000;
  }
  tr4g_item_animate(w,i);return;
 }
 if(w->script_level==4&&i->object==136&&i->active){ /* 416950: four rotating blades. */
  i->aux[3]=50;int active=tr4g_trigger_active(i);i->aux[0]=(int16_t)(active?0xf000:0);i->aux[1]=(int16_t)(active?3:0);
  if(active)tr4g_item_animate(w,i);return;
 }
 if(w->script_level==37&&i->object==135&&i->active){
  i->aux[3]=25;i->aux[0]=(int16_t)(tr4g_trigger_active(i)?0x780:0);i->aux[1]=0;
  if(i->aux[0])tr4g_item_animate(w,i);return;
 }
 if((w->script_level==36&&i->object==154)||(w->script_level==38&&(i->object==154||i->object==155))){
  if(!i->active||!tr4g_trigger_active(i))return;
  int frame=i->pose.frame-w->animations[i->pose.animation].base;
  if(i->object==154){
   if(i->touch_bits){
    uint16_t angle=(uint16_t)(-target_angle(w,i->pose.z-p->z,i->pose.x-p->x)-i->pose.yaw);
    int side=frame==0&&angle>0xa000&&angle<0xe000?-1:frame==33&&angle>0x2000&&angle<0x6000?1:0;
    if(side){i->aux[0]=(int16_t)(side<0?9:42);p->health=0;p->yaw=(int16_t)(i->pose.yaw+side*16384);}
   }
   if(i->aux[0]&&i->aux[0]==frame)return;
  }else if(i->aux[0]<60){
   tr4g_sound_emit(w,107,&i->pose,0);w->camera_script.bounce=(i->aux[0]-92)>>1;i->aux[0]++;return;
  }else if(frame==8)w->camera_script.bounce=-96;
  tr4g_item_animate(w,i);i->touch_bits=0;return;
 }
 if(i->object==151||i->object==152){
  if(!i->active)return;
  int height=i->object==151?1024:2048,raise=tr4g_trigger_active(i);
  if(raise&&!i->aux[2]){alter_block_floor(w,i,-height);i->aux[2]=1;}
  if(raise?i->aux[1]<4096:i->aux[1]>0){
   tr4g_sound_emit(w,149,&i->pose,0);
   if(raise)i->aux[1]+=64;
   if(i->trigger&&abs(i->pose.x-p->x)<10240&&abs(i->pose.y-p->y)<10240&&abs(i->pose.z-p->z)<10240)
    w->camera_script.bounce=i->aux[1]==64||i->aux[1]==4096?-32:-16;
   if(!raise)i->aux[1]-=64;
  }else if(!raise&&i->aux[2]){alter_block_floor(w,i,height);i->aux[2]=0;}
  return;
 }
 if(i->object==150){
  if(!i->active||!tr4g_trigger_active(i))return;
  if(i->trigger){
   int limit=i->aux[0]-(i->trigger&~15)*16;
   if(i->pose.y>limit)i->pose.y-=i->trigger&15;
   i->pose.room=(int16_t)tr4g_query(w,i->pose.room,i->pose.x,i->pose.y,i->pose.z).room;
  }else{
   int pressed=platform_covers(i,p->x,p->z)&&p->y>=i->pose.y&&p->y<=i->pose.y+32&&p->animation!=89;
   i->aux[1]=(int16_t)(pressed?1:-1);
   if(pressed?i->pose.y<i->aux[0]+128:i->pose.y>i->aux[0]){
    tr4g_sound_emit(w,149,&i->pose,0);i->pose.y+=4*i->aux[1];
   }else i->aux[1]=(int16_t)-i->aux[1];
  }
  return;
 }
 if(i->object==118&&w->script_level==2){if(i->active&&tr4g_crumble_step(w,i))tr4g_platform_collapse(w,i);return;}
 if(i->object==144&&i->trigger<0){ /* 414876: one room flip on first active tick. */
  int group=-i->trigger;
  if(i->active&&tr4g_trigger_active(i)&&!i->aux[0]&&group<32){
   tr4g_flip(w,group);w->flip_flags[group]^=0x3e00;i->aux[0]=1;
  }
  return;
 }
 if(i->object==144&&i->trigger==0){ /* Angkor's four stationary fires, 414670. */
  if(!i->active||!tr4g_trigger_active(i))return;
  Tr4GFlame *f=NULL;if(w->nflames<32){f=&w->flames[w->nflames];memset(f,0,sizeof *f);f->x=i->pose.x;f->y=i->pose.y;f->z=i->pose.z;f->room=i->pose.room;f->size=(uint8_t)(i->aux[3]?i->aux[3]:1);f->type=1;if(f->size)w->nflames++;}
  int red=(guide_random(w)&63)+192,green=(guide_random(w)&31)+96;
  if(i->aux[3]){red=red*i->aux[3]>>8;green=green*i->aux[3]>>8;}
  if(f){f->red=red;f->green=green;f->radius=10;}tr4g_sound_emit(w,150,&i->pose,0);return;
 }
 if(i->object==408){ /* TriggerTriggerer 456360, also used as initializer. */
  if(!i->active)return;
  Tr4GQuery q=tr4g_query(w,i->pose.room,i->pose.x,i->pose.y,i->pose.z);i->pose.room=(int16_t)q.room;
  if(q.room<0||(uint32_t)q.room>=w->nr||q.sector<0)return;
  Tr4GSector *s=&w->rooms[q.room].sectors[q.sector];
  for(uint32_t n=0;n<w->nr&&s->pit!=255&&triangle_portal(w,s,i->pose.x,i->pose.z,0)!=1;n++){int at;Tr4GSector *next=sector_at(w,s->pit,i->pose.x,i->pose.z,0,&at);if(!next)break;s=next;}
  unsigned at=s->data;if(!at)return;
  for(unsigned n=0;n<64&&at<w->nfloor;n++){
   unsigned h=word(w,at),type=h&31;
   if(type==20){if(tr4g_trigger_active(i))w->floor[at]|=0x20;else w->floor[at]&=~0x20;return;}
   if(h&0x8000)return;
   if(type==1||floor_shape(type)||ceiling_shape(type))at+=2;
   else if(type==5||type==6||type==19)at++;
   else return;
  }return;
 }
 if(i->object!=132||!i->active)return;
 if(tr4g_trigger_active(i)&&!i->aux[2]){
  if(i->aux[0]==1024)tr4g_sound_emit(w,343,&i->pose,0);
  i->status=1;i->hidden=0;
  if(p->health>0&&spike_contact(w,i,p)){
   int particles,index=i->trigger&7;
   if((i->aux[0]>1024||p->gravity)&&index>2&&index<6&&(p->fall>6||i->aux[0]>1024)){p->health=-1;particles=20;}
   else {p->health=(int16_t)(p->health-8);particles=(guide_random(w)&3)+2;}
   if(index==2||index==6)particles>>=1;
   for(int j=0;j<particles;j++)for(int k=0;k<4;k++)guide_random(w); /* blood positions use control RNG */
   if(p->health<=0){Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);if(i->pose.y>=p->y&&q.floor-p->y<50){set_animation(w,p,149);p->state=p->goal=8;p->gravity=0;}}
  }
  i->aux[0]=(int16_t)(i->aux[0]+128);i->aux[1]=(int16_t)(i->aux[1]+i->aux[0]);
  if(i->aux[1]>=5120){i->aux[1]=5120;if(i->aux[0]>1024)i->aux[0]=(int16_t)(-i->aux[0]>>1);else {i->aux[0]=0;if(!(i->trigger&16)&&p->health>0)i->aux[2]=64;}}
 }else if(tr4g_trigger_active(i)){
  i->aux[0]=(int16_t)(i->aux[0]+(i->aux[0]>>3)+32);i->aux[1]=(int16_t)(i->aux[1]-i->aux[0]);if(i->aux[1]<0){i->aux[0]=1024;i->aux[1]=0;i->status=3;}
  if(i->trigger&32)i->aux[2]=1;else if(i->aux[2])i->aux[2]--;
 }else if(!i->timer){i->aux[0]=(int16_t)(i->aux[0]+(i->aux[0]>>3)+32);if(i->aux[1]>0){i->aux[1]=(int16_t)(i->aux[1]-i->aux[0]);if(i->aux[1]<0)i->aux[1]=0;}}
}
