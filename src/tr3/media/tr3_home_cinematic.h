/* Cinematic controllers 41ab80/41b1d0, FindCinematicRoom 41ac20 and camera 41b090.
   Cinematic coordinates are relative to the initial Lara placement. */
static int cinematic_room(const Tr3Level *l,int x,int y,int z){
 for(unsigned i=0;i<l->room_count;i++){
  const Tr3Room *r=l->rooms+i;
  if(x>=r->x+1024 && x<r->x+((int)r->nx-1)*1024 &&
     z>=r->z+1024 && z<r->z+((int)r->nz-1)*1024 && y>=r->top && y<=r->bottom)return (int)i;
 }
 return -1;
}
int tr3_home_cinematic_init(Tr3Home *h,Tr3Level *l,int angle){
 if(!l || l->lara<0 || !l->cinematic_frames.count || !tr3_model(l,315))return 0;
 memset(h,0,sizeof *h);h->level=l;h->health=1000;h->air=1800;h->sound_random=h->draw_random=0xd371f947u;
 const uint8_t *p=l->items.data+24*l->lara;
 h->room=h->camera_room=tr3_i16(p+2);h->x=tr3_i32(p+4);h->y=tr3_i32(p+8);h->z=tr3_i32(p+12);h->yaw=angle;
 set_anim(h,0,0);h->goal=h->state;
 if(!tr3_home_enable_world(h))return 0;
 HomeWorld *w=l->home_world;w->camera_pose[0]=h->x;w->camera_pose[1]=h->y;w->camera_pose[2]=h->z;w->camera_pose[3]=angle;
 return 1;
}
int tr3_home_cinematic_step(Tr3Home *h,int frame,int lens[2]){
 Tr3Level *l=h->level;HomeWorld *w=l->home_world;
 if(!w || (unsigned)frame>=l->cinematic_frames.count)return 0;
 h->x=w->camera_pose[0];h->y=w->camera_pose[1];h->z=w->camera_pose[2];h->yaw=w->camera_pose[3];
 int point[12];tr3_home_visual_joint(h,0,0,point);
 int room=cinematic_room(l,point[3]>>14,point[7]>>14,point[11]>>14);if(room>=0)h->room=room;
 advance(h);
 for(unsigned i=0;i<w->count;i++){
  /* Object setup 4662fd..46631e assigns the same controller to 148..157.
     CUT6/CUT9 use several of these actors, not only the first slot. */
  Tr3HomeItem *p=w->items+i;if(p->object<148 || p->object>157)continue;
  p->x=w->camera_pose[0];p->y=w->camera_pose[1];p->z=w->camera_pose[2];p->yaw=h->yaw;
  const uint8_t *f=world_item_frame(l,p);int x=tr3_i16(f+12),y=tr3_i16(f+14),z=tr3_i16(f+16);
  room=cinematic_room(l,p->x+((x*sine(p->yaw+16384)+z*sine(p->yaw))>>14),p->y+y,p->z+((z*sine(p->yaw+16384)-x*sine(p->yaw))>>14));if(room>=0)p->room=room;
  world_animate(l,p);
 }
 const uint8_t *f=l->cinematic_frames.data+16*frame;int s=sine(h->yaw),c=sine(h->yaw+16384);
 for(int i=0;i<2;i++){
  int x=tr3_i16(f+6*i),y=tr3_i16(f+6*i+2),z=tr3_i16(f+6*i+4),*out=i?h->eye:h->target;
  out[0]=h->x+((x*c+z*s)>>14);out[1]=h->y+y;out[2]=h->z+((z*c-x*s)>>14);
 }
 room=cinematic_room(l,h->eye[0],h->eye[1],h->eye[2]);if(room>=0)h->camera_room=room;
 lens[0]=tr3_i16(f+12);lens[1]=tr3_i16(f+14);return 1;
}
