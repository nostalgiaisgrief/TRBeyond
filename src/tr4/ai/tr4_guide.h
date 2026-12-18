/* Native ports of root tomb4.exe 441c60, 441ee0, 441f20, 419070.
   No original instructions are executed by this runtime. */
int tr4g_creature_turn(const Tr4GWorld *w,Tr4GItem *item,int maximum){
 Tr4GPlayer *p=&item->pose;Tr4GGuide *g=&item->guide;if(!maximum)return 0;
 int x[3],z[3],blocked[3];const int offset[]={8190,-8190,0};
 for(int j=0;j<3;j++){
  x[j]=p->x+mul_shift(tr4g_sin(w,p->yaw+offset[j]),512,14);
  z[j]=p->z+mul_shift(tr4g_cos(w,p->yaw+offset[j]),512,14);
  int index;Tr4GSector *s=sector_at(w,p->room,x[j],z[j],0,&index);blocked[j]=s?(s->box>>15):0;
 }
 int choice=-1;
 if(blocked[1]&&blocked[2])choice=0;
 else if(blocked[0]&&blocked[2])choice=1;
 else if(blocked[0]||blocked[1])choice=2;
 if(choice>=0){g->target[0]=x[choice];g->target[2]=z[choice];}
 int dx=g->target[0]-p->x,dz=g->target[2]-p->z;
 int angle=(int16_t)(-target_angle(w,dz,dx)-p->yaw);
 int distance=(p->speed*16384)/maximum;
 int32_t square=(int32_t)((uint32_t)dx*(uint32_t)dx+(uint32_t)dz*(uint32_t)dz);
 if(abs(angle)>16384&&square<(int32_t)((uint32_t)distance*(uint32_t)distance))maximum>>=1;
 angle=clamp(angle,-maximum,maximum);p->yaw=(int16_t)(p->yaw+angle);return angle;
}
void tr4g_creature_tilt(Tr4GItem *item,int tilt){
 item->pose.roll=(int16_t)(item->pose.roll+clamp((int16_t)(tilt*4-item->pose.roll),-546,546));
}
void tr4g_creature_joint(Tr4GItem *item,int joint,int angle){
 if(joint<0||joint>=4)return;int16_t *v=&item->guide.joints[joint];
 *v=(int16_t)(*v+clamp((int16_t)(angle-*v),-546,546));*v=(int16_t)clamp(*v,-12288,12288);
}
static int guide_random(Tr4GWorld *w){
 w->tutorial.random=w->tutorial.random*0x41c64e6du+0x3039u;return (w->tutorial.random>>10)&32767;
}
/* 419070 reads GetOutsideRoom's room output even if its subsequent height
   check rejects the point. Preserve that distinction from the return code. */
static int guide_outside_room(const Tr4GWorld *w,int x,int y,int z){
 for(uint32_t j=0;j<w->nr;j++){
  const Tr4GRoom *r=&w->rooms[j];
  if(y<r->top||y>r->bottom||x<r->x+1024||x>r->x+(r->nx-1)*1024||z<r->z+1024||z>r->z+(r->nz-1)*1024)continue;
  return (int)j;
 }return -1;
}
void tr4g_guide_speech(Tr4GWorld *w,Tr4GItem *item,Tr4GPlayer *lara,unsigned input){
 Tr4GTutorial *t=&w->tutorial;Tr4GGuide *g=&item->guide;Tr4GPlayer *p=&item->pose;
 int progress=t->speech_progress;if(progress!=8&&progress!=15)g->sequence=(int8_t)progress;
 if(progress==20&&lara->state!=33)return;
 int seq=g->sequence;if(seq<0||seq>=61)return;p->roll=0;
 if(seq==8||seq==15){
  if(lara->state==10||lara->state==30||lara->state==31){t->play_track=w->guide_tracks[seq];t->play_loop=0;t->completed[seq]=1;g->local=2;}
  tr4g_item_animate(w,item);return;
 }
 switch(item->trigger){
 case 0:{
  Tr4GAiMarker marker=g->marker;if(!tr4g_guide_marker(w,progress,&marker)&&!g->has_marker)return;
  t->letterbox=24;t->fade=255;t->fade_finished=1;t->locked=1;item->trigger++;
  int base=574;for(uint32_t j=0;j<w->nitems;j++)if(w->seeds[j].object==39){base=w->seeds[j].animation;break;}
  set_animation(w,p,base+(seq==14?43:4));p->state=(int16_t)(seq==14?27:1);p->goal=(int16_t)(seq==14?30:1);
  g->marker=marker;g->has_marker=1;p->x=marker.x;p->y=marker.y;p->z=marker.z;
  int angle=-target_angle(w,lara->z-p->z,lara->x-p->x);
  if(seq==14||seq==3){p->yaw=marker.yaw;g->nav.flags|=8;g->max_turn=0;}
  else if(seq==43||seq==53){p->yaw=-24576;g->max_turn=0;}
  else p->yaw=(int16_t)angle;
  int room=guide_outside_room(w,p->x,p->y-64,p->z);if(room>=0)p->room=(int16_t)room;
  lara->yaw=(int16_t)(angle-32768);
  if(lara->state!=33){Tr4GQuery q=tr4g_query(w,lara->room,lara->x,lara->y,lara->z);lara->y=q.floor;set_animation(w,lara,11);lara->state=lara->goal=2;lara->speed=lara->fall=0;lara->gravity=0;}
  break;
 }
 case 1:
  if(t->fade_finished){t->camera_event=1;t->fade=0;item->trigger++;t->play_track=w->guide_tracks[seq];t->play_loop=0;}
  break;
 case 2:
  if((input&512)&&seq!=43&&seq!=53){item->trigger=3;g->mesh_swap&=~0x8000u;if(seq!=14)p->goal=1;break;}
  if(t->active_track!=w->guide_tracks[seq])item->trigger=3;
  if(p->state==1)p->goal=(int16_t)(g->has_marker&&g->marker.flags==36?11:guide_random(w)%3+8);
  else if(p->state!=27){if(g->has_marker&&g->marker.flags==36)g->marker.flags=255;p->goal=1;}
  break;
 case 3:{
  t->camera_event=-1;t->stop_track=1;t->locked=0;t->letterbox=0;item->trigger=0;t->completed[seq]=1;
  int diff=(int)g->marker.yaw-(int)p->yaw;if(diff< -1024)g->required=35;else if(diff>1024)g->required=22;
  p->goal=1;g->local=2;break;
 }
 }
 tr4g_item_animate(w,item);
 if(p->state==11){int frame=p->frame-w->animations[p->animation].base;if(frame==32)g->mesh_swap|=0x8000;if(frame==216)g->mesh_swap&=~0x8000u;}
}
