/* Root torch pickup 457dc9, FireCollision 41f510 and arm control 41f7c0.
   The four JOBY5A wall sconces carry distinct heavy-trigger masks. */
static void torch_collect(Tr4GWorld *w,Tr4GPlayer *p,Tr4GItem *i,int id){
 w->torch=(Tr4GTorch){.held=1,.lit=i->aux[3]&1,.animation=w->object_animation[29],.item=id};
 p->gun_status=4;i->hidden=i->removed=1;i->active=0;i->status=2;i->flags|=0x8100;
 memset(&w->pistols,0,sizeof w->pistols);w->pistols.target=-1;
}
static void torch_flame_contact(Tr4GWorld *w,Tr4GPlayer *p,Tr4GItem *i,int id,unsigned input){
 Tr4GTorch *t=&w->torch;
 if(t->held&&p->gun_status==4&&!t->phase&&((i->status&1)^t->lit)&&i->timer!=-1&&
    (input&TR_ACTION)&&p->state==2&&p->animation==103&&!p->gravity){
  int dx=p->x-i->pose.x,dz=p->z-i->pose.z,y=p->y-i->pose.y;
  int x=mul_shift(dx,tr4g_cos(w,p->yaw),14)-mul_shift(dz,tr4g_sin(w,p->yaw),14);
  int z=mul_shift(dx,tr4g_sin(w,p->yaw),14)+mul_shift(dz,tr4g_cos(w,p->yaw),14);
  if(x>=-256&&x<=256&&y>=0&&y<=1024&&z>=-600&&z<=600&&abs(p->pitch)<=1820&&abs(p->roll)<=1820){
   p->animation=(int16_t)(427+(abs(y)>>8));p->frame=w->animations[p->animation].base;p->state=89;
   t->phase=3;t->pending_lit=1;p->interaction=id;
  }
 }
 if(p->interaction==id&&i->status!=1&&p->state==89&&p->animation>=427&&p->animation<=431&&p->frame==w->animations[p->animation].base+40){
  tr4g_heavy_trigger(w,p,floor_record_at(w,i->pose.room,i->pose.x,i->pose.y,i->pose.z),i->flags&0x3e00);
  i->flags|=0x3e20;i->status=1;i->active=1;i->aux[3]=0;
 }
}
static void torch_release(Tr4GWorld *w,Tr4GPlayer *p){
 Tr4GTorch *t=&w->torch;if(t->item<0||(unsigned)t->item>=w->nitems)return;
 Tr4GItem *i=&w->items[t->item];Tr4GMatrix pose[15];
 int x=0,y=-400,z=0;
 if(tr4g_torch_pose(w,p,pose)){const float *m=pose[13].m;x=(int)(-16*m[0]+32*m[4]+42*m[8]+m[12]);y=(int)(-16*m[1]+32*m[5]+42*m[9]+m[13]);z=(int)(-16*m[2]+32*m[6]+42*m[10]+m[14]);}
 i->pose.x=p->x+mul_shift(x,tr4g_cos(w,p->yaw),14)+mul_shift(z,tr4g_sin(w,p->yaw),14);
 i->pose.y=p->y+y;i->pose.z=p->z+mul_shift(z,tr4g_cos(w,p->yaw),14)-mul_shift(x,tr4g_sin(w,p->yaw),14);
 i->pose.room=p->room;i->pose.yaw=p->yaw;i->pose.pitch=i->pose.roll=0;i->pose.speed=p->speed+50;i->pose.fall=p->fall-50;
 i->pose.animation=(int16_t)w->object_animation[247];i->pose.frame=w->animations[i->pose.animation].base;
 i->flags=0;i->active=1;i->status=1;i->hidden=i->removed=0;i->aux[3]=(int16_t)t->lit;
}
void tr4g_torch_tick(Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 Tr4GTorch *t=&w->torch;
 if(t->phase==3){if(p->state!=89){t->lit=t->pending_lit;t->phase=t->frame=0;t->animation=w->object_animation[29];}}
 else if(!t->phase){
  if(((input&32)&&!p->gravity&&!p->fall&&p->state!=15&&p->state!=28&&p->state!=3&&p->state!=25&&p->state!=26&&p->state!=27)||p->water_status==1){
   t->phase=1;t->frame=1;t->animation=w->object_animation[29]+1;if(p->water_status==1)t->lit=0;
  }
 }else if(t->phase==1){
  if(t->frame<12&&p->gravity){t->phase=t->frame=0;t->animation=w->object_animation[29];}
  else{t->frame++;if(t->frame==12)torch_release(w,p);if(t->frame==27){t->held=t->lit=t->phase=0;p->gun_status=0;}}
 }
 if(t->held&&t->phase!=3)p->gun_status=4;
}
/* Flat-floor branch of torch dynamics 41fb80/42ed0d, including water damping.
   Sloped projectile deflections still require separate EXE comparisons. */
static void torch_world_tick(Tr4GWorld *w,Tr4GItem *i){
 if(!i->active||i->hidden)return;Tr4GPlayer *p=&i->pose;Tr4GPlayer old=*p;
 if(p->fall)p->roll+=910;else if(!p->speed)p->pitch=p->roll=0;
 p->x+=mul_shift(tr4g_sin(w,p->yaw),p->speed,14);p->z+=mul_shift(tr4g_cos(w,p->yaw),p->speed,14);
 if(w->rooms[p->room].flags&1){p->fall+=(5-p->fall)/2;p->speed+=(5-p->speed)/2;i->aux[3]=0;}else p->fall+=6;
 p->y+=p->fall;Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);
 if(!q.valid||q.floor<old.y-32){p->x=old.x;p->y=old.y;p->z=old.z;p->yaw+=32768;p->speed>>=1;}
 else{p->room=(int16_t)q.room;if(p->y>=q.floor){if(p->fall>16)p->fall=(int16_t)clamp(-(p->fall>>2),-100,0);else{p->fall=0;p->speed=(int16_t)clamp(p->speed-3,0,32767);}p->y=q.floor;}else if(p->y<q.ceiling){p->y=q.ceiling;p->fall=(int16_t)-p->fall;}}
}
