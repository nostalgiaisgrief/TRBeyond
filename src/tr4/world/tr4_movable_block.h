/* Owned EXE 4096d0 / 40a040. The block follows Lara's left hand, not a
   constant speed. corner_x/z are interaction-local hand anchors while in
   states 36..38; their existing save fields preserve a mid-push save. */
void tr4g_block_motion(Tr4GWorld *w,Tr4GItem *i,Tr4GPlayer *p,unsigned input,const int32_t hand[3],int can_continue){
 if(!i->active)return;
 int animation=p->animation,dir=((uint16_t)(p->yaw+8192))>>14;
 if(animation==122||animation==123){
  int f=p->frame-w->animations[animation].base;
  int scraping=animation==123?((f>=30&&f<=67)||(f>=78&&f<=125)||(f>=140&&f<=160)):((f>=40&&f<=122)||(f>=130&&f<=170));
  if(scraping){tr4g_sound_emit(w,63,&i->pose,2);i->open=1;}
  else if(i->open){tr4g_sound_emit(w,11,&i->pose,2);i->open=0;}
  int32_t anchor[2];memcpy(anchor,i->aux,sizeof anchor);
  int axis=dir&1,sign=(dir==0||dir==1)?1:-1;if(animation==122)sign=-sign;
  int candidate=anchor[axis?0:1]-(axis?p->corner_x:p->corner_z)+hand[axis?0:2];
  int *position=axis?&i->pose.x:&i->pose.z,delta=candidate-*position;
  if(abs(delta)<512&&delta*sign>0)*position=candidate;
  if(p->frame==w->animations[animation].end-1&&(!(input&TR_ACTION)||!can_continue))p->goal=2;
 }else if(animation==417||animation==418){
  if(p->frame==w->animations[417].base||p->frame==w->animations[418].base){i->pose.x=(i->pose.x&~511)|512;i->pose.z=(i->pose.z&~511)|512;}
  if(p->frame==w->animations[animation].end){
   tr4g_heavy_trigger(w,p,floor_record_at(w,i->pose.room,i->pose.x,i->pose.y-256,i->pose.z),i->flags&0x3e00);
   i->active=i->status=0;
  }
 }
}
