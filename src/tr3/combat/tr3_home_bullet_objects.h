/* ObjectOnLOS 422c30 uses the two faces of the dominant horizontal axis,
   cardinal bounds, strict vertical limits, and room-list order (not nearest). */
static int bullet_object_bounds(const Tr3HomeItem *p,const uint8_t *b,const int from[4],const int to[4]){
 int dx=to[0]-from[0],dy=to[1]-from[1],dz=to[2]-from[2],swap=((uint16_t)(p->yaw+8192)&16384)!=0;
 int bx=swap?8:0,bz=swap?0:8,axis=abs(dz)>abs(dx)?2:0,delta=axis?dz:dx,other=axis?dx:dz;
 if(!delta)return 0;int mask=0,offset=axis?bz:bx,secondary=axis?bx:bz;
 for(int side=0;side<2;side++){
  int distance=(axis?p->z-from[2]:p->x-from[0])+tr3_i16(b+offset+2*side);
  if(((uint32_t)distance^(uint32_t)delta)&0x80000000u)continue;
  int y=(int32_t)((uint32_t)distance*(uint32_t)dy)/delta;
  if(y<=p->y-from[1]+tr3_i16(b+4) || y>=p->y-from[1]+tr3_i16(b+6))continue;
  int lateral=(int32_t)((uint32_t)distance*(uint32_t)other)/delta,base=axis?p->x-from[0]:p->z-from[2];
  if(lateral<base+tr3_i16(b+secondary))mask|=1;else if(lateral>base+tr3_i16(b+secondary+2))mask|=2;else return 1;
 }
 return mask==3;
}
static int bullet_object_on_los(Tr3Home *h,const int from[4],const int to[4]){
 HomeWorld *w=h->level->home_world;
 for(int r=0;r<gun_room_count;r++)for(unsigned before=UINT32_MAX;;){
  Tr3HomeItem *p=NULL;for(unsigned i=0;i<w->count;i++){Tr3HomeItem *q=w->items+i;if(q->room==gun_rooms[r] && q->room_order<before && (!p || q->room_order>p->room_order))p=q;}if(!p)break;before=p->room_order;
  if(p->status==2 || !((p->object>=101 && p->object<=104) || p->object==38 || p->object==373))continue;
  const uint8_t *a=h->level->animations.data+32*p->animation;int rate=a[4]?a[4]:1,elapsed=p->frame-tr3_i16(a+16),sample=elapsed/rate,fraction=elapsed%rate;
  const uint8_t *frame=h->level->frames.data+tr3_u32(a)+sample*a[5]*2;int remaining=tr3_i16(a+18)-sample*rate;if(remaining<rate)rate=remaining;
  int16_t bounds[6];for(int k=0;k<6;k++){int value=tr3_i16(frame+2*k);bounds[k]=(int16_t)(value+(fraction && rate?(tr3_i16(frame+2*a[5]+2*k)-value)*fraction/rate:0));}
  if(bullet_object_bounds(p,(const uint8_t *)bounds,from,to))return (int)(p-w->items);
 }
 return -1;
}
static int bullet_smash(Tr3Home *h,const int from[4],const int to[4]){
 HomeWorld *w=h->level->home_world;int index=bullet_object_on_los(h,from,to);if(index<0)return 0;Tr3HomeItem *p=w->items+index;
 if(p->object==102 && w->campaign_level==6)return 0;
 if(p->object==38 || p->object==373){if(p->status!=1)world_activate(w,p);}else projectile_smash(h,p);return 1;
}
