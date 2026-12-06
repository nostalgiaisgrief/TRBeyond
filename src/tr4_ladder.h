/* Ladder probes and transitions recovered from 42c3c0..42d798. */
/* Candidate coordinates shared by 42cee0/42d160 and 4266e0/426230.
   Keep the EXE's sector-local reflection, including the boundary at 1024. */
static void corner_position(const Tr4GPlayer *p,int left,int outer,int *x,int *z){
 int q=(uint16_t)(p->yaw+8192)>>14,s=(p->x^p->z)&1023;
 int reflect=outer?(left?(q&1):!(q&1)):(left?!(q&1):(q&1));
 if(reflect){*x=(p->x&~1023)-(p->z&1023)+1024;*z=(p->z&~1023)-(p->x&1023)+1024;}
 else {*x=p->x^s;*z=p->z^s;}
 if(outer){int sign=(q<2)?1:-1;if(left){*x+=q&1?sign*1024:-sign*1024;*z+=sign*1024;}else{*x+=sign*1024;*z+=q&1?-sign*1024:sign*1024;}}
}
static void climb_offset(const Tr4GPlayer *p,int front,int side,int *x,int *z,int *dx,int *dz,int reach){
 int q=(uint16_t)(p->yaw+8192)>>14;*x=p->x;*z=p->z;*dx=*dz=0;
 if(q==0){*x+=side;*z+=front;*dz=reach;}else if(q==1){*x+=front;*z-=side;*dx=reach;}else if(q==2){*x-=side;*z-=front;*dz=-reach;}else{*x-=front;*z+=side;*dx=-reach;}
}
static int climb_position(const Tr4GWorld *w,const Tr4GPlayer *p,int front,int side,int origin,int height,int *shift){
 *shift=0;if(!p->climb)return 0;int x,z,dx,dz;climb_offset(p,front,side,&x,&z,&dx,&dz,256);int y=p->y+origin;
 Tr4GQuery q=tr4g_query(w,p->room,x,y-128,z);if(!q.valid)return 0;
 int floor=q.floor-y-height-128;if(floor< -70)return 0;if(floor<0)*shift=floor;
 int ceiling=q.ceiling-y;if(ceiling>70)return 0;if(ceiling>0){if(*shift)return 0;*shift=ceiling;}
 int hang=floor+height>=900;int room=q.room;q=tr4g_query(w,room,x+dx,y,z+dz);floor=q.floor;if(floor!=TR_NO_HEIGHT)floor-=y;
 if(floor>70){ceiling=q.ceiling-y;if(ceiling>=512)return 1;if(ceiling>442){if(*shift<=0){*shift=ceiling-512;return 1;}return -hang;}
  if(ceiling>0)return -hang;if(ceiling> -70&&hang&&*shift<=0){if(*shift>ceiling)*shift=ceiling;return -1;}return 0;
 }
 if(floor>0){if(*shift<0)return 0;if(floor>*shift)*shift=floor;}
 q=tr4g_query(w,p->room,x,y+height,z);q=tr4g_query(w,q.room,x+dx,y+height,z+dz);
 if(q.ceiling==TR_NO_HEIGHT)return 1;ceiling=q.ceiling-y;if(ceiling<=floor||ceiling>=512)return 1;
 if(ceiling>442&&*shift<=0){*shift=ceiling-512;return 1;}return -hang;
}
static int climb_up_position(const Tr4GWorld *w,const Tr4GPlayer *p,int side,int *shift,int *ledge){
 int x,z,dx,dz;climb_offset(p,100,side,&x,&z,&dx,&dz,4);int y=p->y-768;*shift=0;*ledge=TR_NO_HEIGHT;
 Tr4GQuery q=tr4g_query(w,p->room,x,y,z);int ceiling=q.ceiling-y+256;if(ceiling>70)return 0;if(ceiling>0)*shift=ceiling;
 q=tr4g_query(w,q.room,x+dx,y,z+dz);if(q.floor==TR_NO_HEIGHT)return 1;
 int floor=q.floor-y;*ledge=floor;
 if(floor>128){ceiling=q.ceiling-y;if(ceiling>=512)return 1;if(floor-ceiling<=762)return 0;*shift=floor;return -1;}
 if(floor>0&&floor>*shift)*shift=floor;
 q=tr4g_query(w,p->room,x,y+512,z);q=tr4g_query(w,q.room,x+dx,y+512,z+dz);ceiling=q.ceiling-y;
 return ceiling<=floor||ceiling>=512;
}
static int climb_shift(int a,int b,int *out){if(a&&b&&((a<0)!=(b<0)))return 0;*out=!a?b:!b?a:a<0?(a<b?a:b):(a>b?a:b);return 1;}
static int climb_stance(const Tr4GWorld *w,Tr4GPlayer *p){int a,b,shift;if(climb_position(w,p,100,220,-700,512,&a)!=1||climb_position(w,p,100,-220,-700,512,&b)!=1||!climb_shift(a,b,&shift))return 0;p->y+=shift;return 1;}
static int climb_hang(const Tr4GWorld *w,Tr4GPlayer *p,Tr4GContact *c){
 if(!p->climb||p->fall<0)return 0;
 if(((uint16_t)(p->yaw+8192)>>14)&1)p->x+=c->sx;else p->z+=c->sz;
 if(p->move_angle!=p->yaw){
  Tr4GQuery here=ahead_query(w,p,p->yaw,0,0),side=ahead_query(w,p,p->move_angle,128,0);
  int a=(int16_t)(here.ceiling==TR_NO_HEIGHT?TR_NO_HEIGHT:here.ceiling-p->y),b=(int16_t)(side.ceiling==TR_NO_HEIGHT?TR_NO_HEIGHT:side.ceiling-p->y);
  if(abs(a-b)>60)return 0;
 }
 int low=frame_bound(w,p,2),height=frame_bound(w,p,3)-low,shift;
 if(!climb_position(w,p,100,100,low,height,&shift)||!climb_position(w,p,100,-100,low,height,&shift))return 0;
 int r=climb_position(w,p,100,0,low,height,&shift);if(r<0)p->y+=shift;return r!=0;
}
static int ladder_release(const Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 p->gravity=0;p->fall=0;if((input&TR_ACTION)&&p->health>0)return 0;
 set_animation(w,p,34);p->gravity=1;p->speed=2;p->fall=1;p->gun_status=0;return 1;
}
static int ladder_corner(const Tr4GWorld *w,Tr4GPlayer *p,int left){
 if(p->animation!=(left?171:170))return 0;
 int direction=left?-16384:16384;
 for(int outer=0;outer<2;outer++){
  Tr4GPlayer test=*p;corner_position(p,left,outer,&test.x,&test.z);test.yaw=(int16_t)(p->yaw+(outer?-direction:direction));
  unsigned mask=256u<<((uint16_t)(test.yaw+8192)>>14);
  if(!(tr4g_surface_flags(w,p->room,test.x,test.y,test.z)&mask))continue;
  p->corner_x=test.x;p->corner_z=test.z;int shift;
  if(climb_position(w,&test,100,left?-220:220,-512,512,&shift)){p->move_angle=p->yaw;return outer?1:-1;}
 }
 p->move_angle=p->yaw;return 0;
}
/* Corner control 426c50..426ea3. The one-frame terminal animation commits
   the stored destination; releasing Action mid-turn drops at half the angle. */
static int corner_control(const Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 int s=p->state;if(s<107||s>110)return 0;int angle=s==107||s==110?16384:-16384;
 int end=p->animation==(s-107)*2+356||p->animation==(s-107)*2+364;
 if(!(input&TR_ACTION)||p->health<=0){set_animation(w,p,34);p->y+=256;p->gravity=1;p->speed=2;p->fall=1;p->gun_status=0;p->yaw=(int16_t)(p->yaw+angle/2);}
 else if(end){set_animation(w,p,p->corner_ladder?164:96);if(!p->corner_ladder)p->frame+=21;p->x=p->corner_x;p->z=p->corner_z;p->yaw=(int16_t)(p->yaw+angle);}
 return 1;
}
static int ladder_control(const Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 if(corner_control(w,p,input))return 1;int s=p->state;if(s==10)p->corner_ladder=0;if(s<56||s>61)return 0;
 if(s==56)p->corner_ladder=1;
 if(s==56){if(input&(TR_LEFT|TR_STEP_LEFT)){p->goal=58;p->move_angle=(int16_t)(p->yaw-16384);}else if(input&(TR_RIGHT|TR_STEP_RIGHT)){p->goal=60;p->move_angle=(int16_t)(p->yaw+16384);}else if((input&TR_JUMP)&&p->animation==164){p->goal=25;p->gun_status=0;p->move_angle=(int16_t)(p->yaw+32768);}}
 if(s==58&&!(input&(TR_LEFT|TR_STEP_LEFT)))p->goal=56;if(s==60&&!(input&(TR_RIGHT|TR_STEP_RIGHT)))p->goal=56;return 1;
}
static int ladder_collision(const Tr4GWorld *w,Tr4GPlayer *p,const Tr4GPlayer *old,unsigned input){
 int s=p->state;if(s<56||s>61)return 0;if(s==59)return 1;if(ladder_release(w,p,input))return 1;
 int a=0,b=0,la=0,lb=0,ra,rb,shift=0;
 if(s==58||s==60){p->move_angle=(int16_t)(p->yaw+(s==58?-16384:16384));ra=climb_position(w,p,100,s==58?-220:220,-512,512,&a);
  if(ra==1){p->y+=a;p->goal=(input&TR_LEFT)?58:(input&TR_RIGHT)?60:56;}
  else if(!ra){p->x=old->x;p->z=old->z;p->state=p->goal=56;
   if(old->state!=56)set_animation(w,p,164);
   else {int corner=(input&(TR_LEFT|TR_RIGHT))?ladder_corner(w,p,(input&TR_LEFT)!=0):0;
    if(corner)set_animation(w,p,corner>0?((input&TR_LEFT)?363:365):((input&TR_LEFT)?367:369));
    else {p->animation=old->animation;p->frame=old->frame;tr4g_animate(w,p);}
   }
  }
  else{Tr4GItem item={0};item.pose=*p;item.pose.goal=10;for(int n=0;n<4096&&item.pose.state!=10;n++)tr4g_item_animate(w,&item);*p=item.pose;p->x=old->x;p->z=old->z;}return 1;
 }
 if(s==56&&p->animation==164){
  if((input&TR_FORWARD)&&p->goal!=19){p->goal=56;ra=climb_up_position(w,p,220,&a,&la);rb=climb_up_position(w,p,-220,&b,&lb);
   if(ra&&rb){if(ra<0||rb<0){if(abs(la-lb)<=120){p->goal=19;p->y+=(la+lb)/2-256;}}else if(climb_shift(a,b,&shift)){p->goal=57;p->y+=shift;}}
  }else if((input&TR_BACK)&&p->goal!=10){p->goal=56;p->y+=256;ra=climb_position(w,p,100,220,-512,512,&a);rb=climb_position(w,p,100,-220,-512,512,&b);p->y-=256;
   if(ra&&rb&&climb_shift(a,b,&shift)){if(ra==1&&rb==1){p->goal=61;p->y+=shift;}else p->goal=10;}
  }return 1;
 }
 if((s==57&&p->animation==161)||(s==61&&p->animation==168)){
  int f=p->frame-w->animations[p->animation].base,d=f==0?0:f==28||f==29?256:f==57?512:INT_MAX;if(d==INT_MAX)return 1;if(s==57)d=-d;
  p->y+=d+(s==57?-256:256);
  if(s==57){ra=climb_up_position(w,p,220,&a,&la);rb=climb_up_position(w,p,-220,&b,&lb);}else{ra=climb_position(w,p,100,220,-512,512,&a);rb=climb_position(w,p,100,-220,-512,512,&b);}
  p->y+=s==57?256:-256;
  if(!ra||!rb||!(input&(s==57?TR_FORWARD:TR_BACK))){p->goal=56;if(d)tr4g_animate(w,p);return 1;}
  if(s==57&&(ra<0||rb<0)){p->goal=56;tr4g_animate(w,p);if(abs(la-lb)<=120){p->goal=19;p->y+=(la+lb)/2-256;}return 1;}
  if(s==61){if(!climb_shift(a,b,&shift)){p->goal=56;tr4g_animate(w,p);return 1;}if(ra<0||rb<0){set_animation(w,p,164);p->goal=10;tr4g_animate(w,p);return 1;}}
  p->goal=(int16_t)s;p->y-=d;
 }return 1;
}
