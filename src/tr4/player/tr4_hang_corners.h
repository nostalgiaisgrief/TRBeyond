/* Ledge corner candidates and clearance: root EXE 426230..426ab0. */
static int corner_floor(const Tr4GWorld *w,const Tr4GPlayer *p,int angle,int distance){
 Tr4GQuery q=ahead_query(w,p,angle,distance,762);return (int16_t)(q.floor==TR_NO_HEIGHT?TR_NO_HEIGHT:q.floor-p->y);
}
static int hang_corner_clear(const Tr4GWorld *w,Tr4GPlayer *p,const Tr4GPlayer *old,Tr4GContact *c){
 if(corner_floor(w,p,p->move_angle,100)<200)return 0;
 int q=(uint16_t)(p->yaw+8192)>>14;
 if(q==0)p->z+=4;else if(q==1)p->x+=4;else if(q==2)p->z-=4;else p->x-=4;
 p->move_angle=p->yaw;*c=tr4g_contact(w,p,old,762,32512,-512,0,0);
 /* 446d20 checks the input room and every directly connected portal room. */
 if(traversal_static_blocked(w,p))return 0;
 /* The comparison at 4266a4 uses right_floor2 (offset 3c), whose room
    follows centre -> front -> left2 -> right2 rather than the primary side. */
 Tr4GSample left,right;secondary_sides(w,p,762,100,&left,&right);
 return c->mid.ceiling<0&&c->type==1&&abs(c->front.floor-right.floor)<60;
}
static int hang_corner(const Tr4GWorld *w,Tr4GPlayer *p,const Tr4GPlayer *old,int left,Tr4GContact *c){
 if(p->animation!=96)return 0;
 int front=c->front.floor,q=(uint16_t)(p->yaw+8192)>>14,direction=left?-16384:16384;
 for(int outer=0;outer<2;outer++){
  if(outer&&corner_floor(w,p,p->yaw+direction,116)<0)return 0;
  Tr4GPlayer test=*p;corner_position(p,left,outer,&test.x,&test.z);p->corner_x=test.x;p->corner_z=test.z;
  test.yaw=(int16_t)(p->yaw+(outer?-direction:direction));
  int good=hang_corner_clear(w,&test,old,c);p->move_angle=p->yaw;
  if(!good)continue;
  if(p->climb){
   unsigned mask=256u<<((uint16_t)(test.yaw+8192)>>14);
   if(tr4g_surface_flags(w,p->room,p->corner_x,p->y,p->corner_z)&mask)return outer?1:-1;
   if(!outer)continue;
   int floor=corner_floor(w,p,p->yaw,116);return abs(c->front.floor-floor)<=60&&floor>=-768?1:0;
  }
  if(abs(front-c->front.floor)>60)continue;
  if(!outer)return -1;
  int offset=(q&1?p->z:p->x)&1023;
  int low=left?(q==0||q==3):(q==1||q==2);
  if(low?offset<=512:offset>=512)return 1;
 }
 return 0;
}
/* Diagnostic entry: exercise the unmodified geometry against the EXE probes. */
int tr4g_corner_probe(const Tr4GWorld *w,Tr4GPlayer *p,int left,int ladder,int front){
 if(ladder)return ladder_corner(w,p,left);
 Tr4GContact c={0};c.front.floor=front;return hang_corner(w,p,p,left,&c);
}
