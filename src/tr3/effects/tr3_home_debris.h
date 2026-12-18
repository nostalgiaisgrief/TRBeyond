/* ExplodingDeath 455370. The existing FX arena owns the 40-byte body records. */
static void world_explode_meshes(Tr3Home *h,Tr3HomeItem *p,unsigned mask,int damage){
 HomeWorld *w=h->level->home_world;const uint8_t *model=tr3_model(h->level,(unsigned)p->object);if(!model)return;
 int count=tr3_i16(model+4);if(count<1 || count>32)return;
 const uint8_t *f=world_item_frame(h->level,p);HomeJoint m={{{16384,0,0},{0,16384,0},{0,0,16384}},{0,0,0}},stack[32];int depth=0,extra=0;
 joint_rotate(&m,1,p->yaw);joint_rotate(&m,0,p->pitch);joint_rotate(&m,2,p->roll);joint_translate(&m,tr3_i16(f+12),tr3_i16(f+14),tr3_i16(f+16));f+=18;
 for(int i=0;i<count;i++){
  unsigned flags=0;if(i){const uint8_t *b=h->level->trees.data+4*(tr3_u32(model+8)+(i-1)*4);flags=tr3_u32(b);if((flags&1) && depth)m=stack[--depth];if((flags&2) && depth<32)stack[depth++]=m;joint_translate(&m,tr3_i32(b+4),tr3_i32(b+8),tr3_i32(b+12));}
  joint_frame(&m,&f);
  if(p->object==16){const uint8_t *data=(const uint8_t *)&w->quad;if((flags&8) && extra<20)joint_rotate(&m,1,tr3_i16(data+2*extra++));if((flags&4) && extra<20)joint_rotate(&m,0,tr3_i16(data+2*extra++));if((flags&16) && extra<20)joint_rotate(&m,2,tr3_i16(data+2*extra++));}
  /* The warrior stores joint angles here, not the removed-mesh mask. */
  if(p->object==45){if(i==1){joint_rotate(&m,0,p->item_flags[0]);joint_rotate(&m,2,p->item_flags[1]);}if(i==8)joint_rotate(&m,1,p->item_flags[2]);}
  unsigned bit=1u<<i;if(!(mask&bit) || (p->object!=45 && ((unsigned)p->item_flags[0]&bit)))continue;
  if(tr3_nav_random(&w->control_random)&3)continue;
  int id=tr3_effect_slot_create(&w->effects);if(id>=0){
   Tr3GunShell *b=w->shells+id;w->effects.object[id]=303;
   b->x=p->x+(int)(m.t[0]>>14);b->y=p->y+(int)(m.t[1]>>14);b->z=p->z+(int)(m.t[2]>>14);b->room=(int16_t)p->room;
   b->yaw=(int16_t)(2*tr3_nav_random(&w->control_random)-32768);b->speed=(int16_t)(tr3_nav_random(&w->control_random)>>8);b->fall=(int16_t)(-tr3_nav_random(&w->control_random)>>8);
   b->bounces=p->object==16?0:(tr3_nav_random(&w->control_random)&3)|(damage<<2);b->object=303;b->frame=(int16_t)(tr3_u16(model+6)+i);b->shade=0x4210;
  }
  if(p->object!=45)p->item_flags[0]|=(int)bit;
 }
}
static void world_quad_destroy(Tr3Home *h,Tr3HomeItem *bike){
 HomeWorld *w=h->level->home_world;
 if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_QUAD_EXPLOSION,(int)(bike-w->items),&w->control_random);
 world_explode_meshes(h,bike,~1u,1);world_deactivate(w,bike);bike->status=2;bike->flags|=0x8000;bike->room=255;world_link_room(w,bike);
 world_sound(h,105,-1,0,0,0,0);world_sound(h,106,-1,0,0,0,0);w->course.vehicle=-1;
}
static void world_quad_rider_explode(Tr3Home *h){
 HomeWorld *w=h->level->home_world;Tr3HomeItem *p=w->items+h->level->lara;
 p->object=0;p->x=h->x;p->y=h->y;p->z=h->z;p->room=h->room;p->pitch=h->pitch;p->yaw=h->yaw;p->roll=h->roll;p->animation=h->animation;p->frame=h->frame;
 world_explode_meshes(h,p,~0u,1);p->flags|=0x100;h->health=0;
}
int tr3_home_kayak_paddle(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w && w->course.vehicle>=0 && w->items[w->course.vehicle].object==14 && ((unsigned)w->items[w->course.vehicle].open&0x80000000u);}
unsigned tr3_home_lara_mesh_mask(const Tr3Home *h){HomeWorld *w=h->level->home_world;unsigned mask=w && h->level->lara>=0?~(unsigned)w->items[h->level->lara].item_flags[0]:~0u;return tr3_home_kayak_paddle(h)?mask&~127u:mask;}
