/* Pulley collision 4622c0, Lara control 427940, initialization 453e40. */
static void pulley_contact(Tr4GWorld *w,Tr4GPlayer *p,Tr4GItem *i,int id,unsigned input){
 if(i->flags&0x100)return;
 int aligning=p->moving&&p->interaction==id;
 if(!aligning&&(!((input&TR_ACTION)&&!p->gun_status&&p->state==2&&p->animation==103&&!p->gravity)))return;
 Tr4GPlayer target=i->pose;target.yaw=p->yaw;
 int dx=p->x-target.x,dz=p->z-target.z,sn=tr4g_sin(w,target.yaw),cs=tr4g_cos(w,target.yaw);
 int x=(int32_t)((uint32_t)dx*cs-(uint32_t)dz*sn)>>14,z=(int32_t)((uint32_t)dx*sn+(uint32_t)dz*cs)>>14;
 if(abs(x)>256||abs(z)>512||p->y!=target.y||abs((int16_t)(p->pitch-target.pitch))>1820||abs((int16_t)(p->roll-target.roll))>1820){if(aligning){p->moving=0;p->gun_status=0;}return;}
 if(i->aux[1])return;
 if(move_to_item_height(w,p,&target,-148,target.y,target.pitch)){
  int goal=p->goal;set_animation(w,p,339);p->goal=(int16_t)goal;p->state=104;p->moving=0;p->gun_status=1;i->active=i->status=1;i->flags|=0x20;
 }
 p->interaction=id;
}
void tr4g_pulley_control(Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 if(p->interaction<0||(unsigned)p->interaction>=w->nitems)return;
 Tr4GItem *i=&w->items[p->interaction];if(i->object!=321)return;
 p->goal=(input&TR_ACTION)&&i->trigger?104:2;
 if(p->animation==340&&p->frame==w->animations[340].base+44&&i->trigger&&!i->aux[1]){
  if(!--i->trigger){i->status=2;i->aux[2]=1;if(i->aux[3]<0)i->aux[0]=1;else i->trigger=abs(i->aux[3]);}
  else if(i->aux[2]){i->aux[2]=0;i->status=2;}
 }
 if(p->animation==341&&p->frame==w->animations[341].end-1)p->gun_status=0;
}
