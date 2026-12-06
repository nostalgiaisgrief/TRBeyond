/* Water height 44a390; swim controls 431c10..431e58 / 432620..4328ba.
   Coordinates use the original Y-down convention and quarter-speed swimming. */
int tr4g_water_height(const Tr4GWorld *w,int room,int x,int z){
 Tr4GSector *s=NULL;int index;
 for(uint32_t n=0;n<w->nr;n++){s=sector_at(w,room,x,z,1,&index);if(!s)return TR_NO_HEIGHT;int next=door(w,s);if(next==255)break;room=next;}
 if(!s)return TR_NO_HEIGHT;int wet=!!(w->rooms[room].flags&1);
 for(uint32_t n=0;n<w->nr;n++){
  int next=wet?s->sky:s->pit;
  if(next==255||triangle_portal(w,s,x,z,wet)==1)return wet?w->rooms[room].top:TR_NO_HEIGHT;
  if(next<0||(uint32_t)next>=w->nr)return TR_NO_HEIGHT;
  if(!!(w->rooms[next].flags&1)!=wet)return wet?w->rooms[next].bottom:w->rooms[next].top;
  room=next;s=sector_at(w,room,x,z,0,&index);if(!s)return TR_NO_HEIGHT;
 }return TR_NO_HEIGHT;
}
/* GetWaterDepth 432bf0 uses the boundary sector height, not room bounds. */
static int water_depth(const Tr4GWorld *w,int room,int x,int y,int z){
 Tr4GSector *s=NULL;int index,initial=room;
 for(uint32_t n=0;n<w->nr;n++){s=sector_at(w,room,x,z,1,&index);if(!s)return TR_NO_HEIGHT;int next=door(w,s);if(next==255)break;room=next;initial=room;}
 if(!s)return TR_NO_HEIGHT;int wet=!!(w->rooms[room].flags&1);
 for(uint32_t n=0;n<w->nr;n++){
  int next=wet?s->sky:s->pit;if(next==255)return wet?32767:TR_NO_HEIGHT;
  if((uint32_t)next>=w->nr)return TR_NO_HEIGHT;
  if(!!(w->rooms[next].flags&1)!=wet){Tr4GQuery q=tr4g_query(w,initial,x,y,z);return q.floor-(wet?s->ceiling:s->floor)*256;}
  room=next;s=sector_at(w,room,x,z,0,&index);if(!s)return TR_NO_HEIGHT;
 }return TR_NO_HEIGHT;
}
static void swim_steer(Tr4GPlayer *p,unsigned input){
 if(input&TR_FORWARD)p->pitch-=364;else if(input&TR_BACK)p->pitch+=364;
 turn_control(p,input,1092);if(input&TR_LEFT)p->roll-=546;else if(input&TR_RIGHT)p->roll+=546;
}
static void water_control(const Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 int s=p->state;
 if(p->water_status==1){
  if(s==35){if(input&TR_FORWARD)p->pitch-=182;return;}
  if(s==66){p->fall=0;return;}
  if(s==44){p->fall=(int16_t)(p->fall>8?p->fall-8:0);p->pitch=(int16_t)(p->pitch< -364?p->pitch+364:p->pitch>364?p->pitch-364:0);return;}
  if(s!=13&&s!=17&&s!=18)return;
  if(p->health<=0){p->goal=44;return;}
  if(input&TR_ROLL){int goal=p->goal;set_animation(w,p,203);p->goal=(int16_t)goal;return;}
  swim_steer(p,input);
  if(s==17){p->fall=(int16_t)clamp(p->fall+8,0,200);if(!(input&TR_JUMP))p->goal=18;}
  else {if(input&TR_JUMP)p->goal=17;p->fall=(int16_t)(p->fall>6?p->fall-6:0);if(s==18&&p->fall<=133)p->goal=13;if(s==13&&p->gun_status==1)p->gun_status=0;}
 }else{
  if(s==33){p->fall=(int16_t)(p->fall>4?p->fall-4:0);if(p->health<=0){p->goal=44;return;}
   if(input&TR_LEFT)p->yaw-=728;else if(input&TR_RIGHT)p->yaw+=728;
   if(input&TR_FORWARD)p->goal=34;else if(input&TR_BACK)p->goal=47;
   if(input&TR_STEP_LEFT)p->goal=48;else if(input&TR_STEP_RIGHT)p->goal=49;
   if(input&TR_JUMP){if(++p->dive_count==10)p->goal=17;}else p->dive_count=0;
  }else if(s==34||s==47||s==48||s==49){
   if(p->health<=0){p->goal=44;return;}p->dive_count=0;int turn=s==34?728:364;
   if(input&TR_LEFT)p->yaw=(int16_t)(p->yaw-turn);else if(input&TR_RIGHT)p->yaw=(int16_t)(p->yaw+turn);
   if(!(input&(s==34?TR_FORWARD:s==47?TR_BACK:s==48?TR_STEP_LEFT:TR_STEP_RIGHT))||(s==34&&(input&TR_JUMP)))p->goal=33;
   p->fall=(int16_t)clamp(p->fall+8,0,60);
  }
 }
}
static void water_enter(const Tr4GWorld *w,Tr4GPlayer *p){
 int previous=p->water_status;
 int surface=tr4g_water_height(w,p->room,p->x,p->z),depth=water_depth(w,p->room,p->x,p->y,p->z),d=surface==TR_NO_HEIGHT?TR_NO_HEIGHT:p->y-surface;
 int wet=p->room>=0&&(uint32_t)p->room<w->nr&&(w->rooms[p->room].flags&1);
 if(!p->water_status){
  if(d>=256&&depth>474&&wet){
   p->water_status=1;p->air=1800;p->gravity=0;p->y+=100;
   if(p->state==52||p->state==53){p->pitch=(int16_t)(p->state==52?-8190:-15470);p->goal=35;tr4g_animate(w,p);p->fall=(int16_t)(p->fall*2);}
   else {p->pitch=-8190;int fall=p->fall;set_animation(w,p,112);p->goal=17;p->fall=(int16_t)(fall*3/2);}
  }
  else if(d>256&&depth!=TR_NO_HEIGHT&&depth<=474){p->water_status=4;if(!p->gravity)p->goal=2;}
 }
 if(previous==4||(previous==0&&d>=256)){
  if(d<256){p->water_status=0;if(p->state==65)p->goal=1;}
  else if(d>730){int s=p->state;set_animation(w,p,s==16?140:s==21?144:s==22?143:116);p->water_status=2;p->y+=1-d;p->pitch=p->roll=p->fall=0;p->gravity=0;p->dive_count=0;}
 }else if(p->water_status==1&&!wet){
  if(depth!=TR_NO_HEIGHT&&abs(d)<256){p->water_status=2;p->y=surface+1;set_animation(w,p,114);p->fall=p->pitch=p->roll=0;p->dive_count=11;}
  else {int speed=p->fall/4;set_animation(w,p,34);p->water_status=0;p->speed=(int16_t)speed;p->fall=0;p->gravity=1;p->pitch=p->roll=0;}
 }else if(p->water_status==2&&!wet){
  if(d>256){set_animation(w,p,103);p->goal=65;p->water_status=4;p->fall=p->pitch=p->roll=0;}
  else if(surface==TR_NO_HEIGHT){int speed=p->fall/4;set_animation(w,p,34);p->water_status=0;p->speed=(int16_t)speed;p->fall=0;p->gravity=1;p->pitch=p->roll=0;}
 }
}
static int surface_exit(const Tr4GWorld *w,Tr4GPlayer *p,Tr4GContact *c,unsigned input){
 int angle,h=c->front.floor+700;
 if(c->type!=1||!(input&TR_ACTION)||p->gun_status||abs(c->left.floor-c->right.floor)>=60||c->front.ceiling>0||c->mid.ceiling> -384||h<=-512||h>316||!cardinal_yaw(p->yaw,6370,&angle))return 0;
 /* 431f96..431fa4 updates the room above the water before snapping X/Z. */
 p->y+=h-5;Tr4GQuery room=tr4g_query(w,p->room,p->x,p->y-381,p->z);if(room.valid)p->room=(int16_t)room.room;
 p->yaw=(int16_t)angle;
 int quad=(uint16_t)p->yaw>>14;if(quad==0)p->z=(p->z&~1023)+1124;else if(quad==1)p->x=(p->x&~1023)+1124;else if(quad==2)p->z=(p->z&~1023)-100;else p->x=(p->x&~1023)-100;
 set_animation(w,p,h< -128?111:h<128?191:193);p->goal=2;p->water_status=0;p->gun_status=1;p->gravity=0;p->pitch=p->roll=p->speed=p->fall=0;return 1;
}
void tr4g_water_current(const Tr4GWorld *w,Tr4GPlayer *p,Tr4GPlayer *old){
 if(p->current>0&&(uint32_t)p->current<=w->nsinks){
  const Tr4GSink *s=&w->sinks[p->current-1];int angle=target_angle(w,p->x-s->x,p->z-s->z)-16384;
  p->current_x=(int16_t)(p->current_x+((((tr4g_sin(w,angle)/4*s->strength)>>2)-p->current_x)>>4));
  p->current_z=(int16_t)(p->current_z+((((tr4g_cos(w,angle)/4*s->strength)>>2)-p->current_z)>>4));
  p->y+=(s->y-p->y)>>4;
 }else{
  int x=p->current_x,z=p->current_z;
  x-=x>>(abs(x)>16?4:abs(x)>8?3:2);z-=z>>(abs(z)>16?4:abs(z)>8?3:2);
  p->current_x=(int16_t)(abs(x)<4?0:x);p->current_z=(int16_t)(abs(z)<4?0:z);
  if(!p->current_x&&!p->current_z)return;
 }
 p->x+=p->current_x>>8;p->z+=p->current_z>>8;p->current=0;
 Tr4GPlayer probe=*p;probe.y+=200;probe.move_angle=(int16_t)target_angle(w,p->x-old->x,p->z-old->z);
 Tr4GContact c=contact_radius(w,&probe,old,400,32512,-400,400,0,300);
 if(c.type==1){if(p->pitch>6370)p->pitch+=364;else if(p->pitch< -6370)p->pitch-=364;else p->fall=0;}
 else if(c.type==8)p->pitch-=364;else if(c.type==16)p->fall=0;
 else if(c.type==2)p->yaw+=910;else if(c.type==4)p->yaw-=910;
 if(c.mid.floor<0&&c.mid.floor!=TR_NO_HEIGHT)p->y+=c.mid.floor;
 shift_player(p,&c);old->x=p->x;old->y=p->y;old->z=p->z;
}
static void water_tick(const Tr4GWorld *w,Tr4GWorld *scene,Tr4GPlayer *p,unsigned input){
 Tr4GPlayer old=*p;p->blocked=0;p->gravity=0;water_control(w,p,input);
 p->roll=(int16_t)(p->roll< -364?p->roll+364:p->roll>364?p->roll-364:0);
 if(p->water_status==1){p->pitch=(int16_t)clamp(p->pitch,-15470,15470);p->roll=(int16_t)clamp(p->roll,-4004,4004);p->turn=(int16_t)(p->turn< -364?p->turn+364:p->turn>364?p->turn-364:0);p->yaw=(int16_t)(p->yaw+p->turn);}
 if(p->current)tr4g_water_current(w,p,&old);
 tr4g_animate(w,p);
 if(p->water_status==1){
  p->y-=mul_shift(tr4g_sin(w,p->pitch),p->fall,16);p->x+=mul_shift(mul_shift(tr4g_sin(w,p->yaw),p->fall,16),tr4g_cos(w,p->pitch),14);p->z+=mul_shift(mul_shift(tr4g_cos(w,p->yaw),p->fall,16),tr4g_cos(w,p->pitch),14);
  if(scene){tr4g_darts_contact(scene,p,&old,300);tr4g_solid_contact(scene,p,&old,300,input);tr4g_interact(scene,p,input);}
  p->move_angle=p->yaw;int height=abs(mul_shift(tr4g_sin(w,p->pitch),762,14));if(height<200)height=200;
  Tr4GPlayer probe=*p;probe.y+=height/2;Tr4GContact c=contact_radius(w,&probe,&old,height,32512,-64,400,0,300);shift_player(p,&c);
  if(c.type==1){if(p->pitch>8190)p->pitch+=364;else if(p->pitch< -8190)p->pitch-=364;else p->fall=0;}
  else if(c.type==8){if(p->pitch>=-8190)p->pitch-=364;}else if(c.type==16)p->fall=0;
  else if(c.type==2)p->yaw+=910;else if(c.type==4)p->yaw-=910;else if(c.type==32){p->x=old.x;p->y=old.y;p->z=old.z;p->fall=0;}
  if(c.type!=32&&c.mid.floor<0&&c.mid.floor!=TR_NO_HEIGHT){p->y+=c.mid.floor;p->pitch+=364;}
  Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);int depth=water_depth(w,q.room,p->x,p->y,p->z);
  if(depth==TR_NO_HEIGHT){p->x=old.x;p->y=old.y;p->z=old.z;p->fall=0;}
  else if(depth<=512){set_animation(w,p,192);p->goal=2;p->water_status=4;p->pitch=p->roll=p->speed=p->fall=0;p->y=q.floor;}
 }else{
  p->x+=mul_shift(tr4g_sin(w,p->move_angle),p->fall,16);p->z+=mul_shift(tr4g_cos(w,p->move_angle),p->fall,16);
  if(scene){tr4g_darts_contact(scene,p,&old,100);tr4g_solid_contact(scene,p,&old,100,input);tr4g_interact(scene,p,input);}
  int s=p->state;p->move_angle=(int16_t)(p->yaw+(s==47?32768:s==48?-16384:s==49?16384:0));
  if(s==33&&p->goal==17){set_animation(w,p,119);p->goal=17;p->pitch=-8190;p->fall=80;p->water_status=1;}
  Tr4GPlayer probe=*p;probe.y+=700;Tr4GContact c=tr4g_contact(w,&probe,&old,800,32512,s==34?-384:-128,100,0);shift_player(p,&c);
  if((c.type&0x39)||(c.mid.floor<0&&(c.mid.type==2||c.mid.type==3))){p->fall=0;p->x=old.x;p->y=old.y;p->z=old.z;}
  else if(c.type==2)p->yaw+=910;else if(c.type==4)p->yaw-=910;
  int surface=tr4g_water_height(w,p->room,p->x,p->z);
  if(surface!=TR_NO_HEIGHT&&surface-p->y<=-100){set_animation(w,p,119);p->goal=17;p->pitch=-8190;p->fall=80;p->water_status=1;}
  else if(c.type!=1&&c.mid.type!=2&&c.mid.type!=3&&c.mid.floor<0){
   if(c.mid.floor< -128){set_animation(w,p,190);p->goal=2;}
   else if(p->goal==48)p->goal=22;else if(p->goal==49)p->goal=21;else set_animation(w,p,177);
   p->y+=c.front.floor+695;p->water_status=4;p->pitch=p->roll=p->speed=p->fall=0;
  }
  else if(s==34)surface_exit(w,p,&c,input);
 }
 Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y+(old.water_status==2?100:0),p->z);if(q.valid)p->room=(int16_t)q.room;p->ticks++;
}




