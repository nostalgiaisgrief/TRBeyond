/* Switch 317, collision 463400 and controller 4632f0. The door index
   follows the switch index in the authored sector trigger. */
static int lift_door(const Tr4GWorld *w,const Tr4GItem *i,int id){
 const Tr4GPlayer *s=&i->pose;
 unsigned at=floor_record_at(w,s->room,s->x,s->y,s->z);
 while(at&&at+3<w->nfloor){
  unsigned h=word(w,at++),type=h&31;
  if(type==4){
   if(((h>>8)&63)!=2||(word(w,at+1)&1023)!=(unsigned)id)return -1;
   unsigned action=word(w,at+2),door_id=action&1023;
   if((action&0x3c00)||door_id>=w->nitems)return -1;
   const Tr4GItem *door=&w->items[door_id];
   return is_door(door->object)&&door->trigger==1?(int)door_id:-1;
  }
  if(h&0x8000)break;
  if(type==1||floor_shape(type)||ceiling_shape(type))at++;
 }
 return -1;
}
static int lift_switch_ready(const Tr4GItem *i,const Tr4GPlayer *p,int id,unsigned input){
 if(i->status||(i->flags&0x100))return 0;
 return (p->moving&&p->interaction==id)||((input&TR_ACTION)&&!p->gun_status&&!p->gravity&&p->state==2&&p->animation==103);
}
static int lift_switch_bounds(const Tr4GWorld *w,const Tr4GItem *i,const Tr4GPlayer *p){
 const Tr4GPlayer *s=&i->pose;int dx=p->x-s->x,dz=p->z-s->z,sn=tr4g_sin(w,s->yaw),cs=tr4g_cos(w,s->yaw);
 int x=(int32_t)((uint32_t)dx*cs-(uint32_t)dz*sn)>>14,z=(int32_t)((uint32_t)dx*sn+(uint32_t)dz*cs)>>14;
 return abs(x)<=512&&z>=-1536&&z<=-512&&p->y==s->y&&abs((int16_t)(p->pitch-s->pitch))<=1820&&
        abs((int16_t)(p->yaw-s->yaw))<=5460&&abs((int16_t)(p->roll-s->roll))<=1820;
}
static void lift_switch_contact(Tr4GWorld *w,Tr4GPlayer *p,Tr4GItem *i,int id,unsigned input){
 if(!lift_switch_ready(i,p,id,input))return;
 if(!lift_switch_bounds(w,i,p)){
  if(p->moving&&p->interaction==id){p->moving=0;p->gun_status=0;}
  return;
 }
 int target=lift_door(w,i,id);if(target<0)return;
 if(!move_to_item_height(w,p,&i->pose,-856,i->pose.y,i->pose.pitch)){p->interaction=id;return;}
 p->moving=0;p->gun_status=1;p->interaction=target;set_animation(w,p,322);
 i->active=i->status=1;i->flags|=0x20;i->pose.goal=1;
 Tr4GItem *door=&w->items[target];
 if(!door->open){
  door->active=door->status=1;door->flags|=0x20;
  door->aux[2]=(int16_t)door->pose.y;door->aux[3]=(int16_t)((uint32_t)door->pose.y>>16);
 }
}
static void lift_switch_tick(Tr4GWorld *w,Tr4GPlayer *p,Tr4GItem *i,unsigned input){
 if(!i->active)return;
 tr4g_item_animate(w,i);
 if(i->pose.state==1){
  if(i->pose.goal==1&&!(input&TR_ACTION)){p->goal=2;i->pose.goal=0;}
  if(p->animation==321&&p->frame==w->animations[321].base+10&&p->interaction>=0&&(unsigned)p->interaction<w->nitems)
   w->items[p->interaction].aux[0]=40;
 }else if(i->pose.frame==w->animations[i->pose.animation].end){
  i->pose.state=0;i->active=i->status=0;set_animation(w,p,11);p->gun_status=0;
 }
}
