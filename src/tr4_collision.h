/* Static-world portion of GetCollisionInfo 0x446170 and dry-land responses.
   Included by runtime.c to share the original fixed-point arithmetic helpers. */
static Tr4GSample sample(const Tr4GWorld *w,const Tr4GPlayer *p,int x,int z,int height){
 Tr4GQuery q=tr4g_query(w,p->room,x,p->y-height-160,z);
 Tr4GSample s={q.floor==TR_NO_HEIGHT?TR_NO_HEIGHT:q.floor-p->y,q.ceiling==TR_NO_HEIGHT?TR_NO_HEIGHT:q.ceiling-(p->y-height),q.type};return s;
}
static int grid_shift(int a,int b){return (a>>10)==(b>>10)?0:(b>>10)>(a>>10)?1025-(a&1023):-1-(a&1023);}
/* Secondary side samples retain the room from the forward/preceding sample
   (44667f, 446834); primary side samples restart in the input room. */
static void secondary_sides(const Tr4GWorld *w,const Tr4GPlayer *p,int height,int r,Tr4GSample *left,Tr4GSample *right){
 int q=(uint16_t)(p->move_angle+8192)>>14;
 const int corners[4][4]={{-r,r,r,r},{r,r,r,-r},{r,-r,-r,-r},{-r,-r,-r,r}};
 int fx=mul_shift(tr4g_sin(w,p->move_angle),r,14),fz=mul_shift(tr4g_cos(w,p->move_angle),r,14);
 if(q==0)fz=r;else if(q==1)fx=r;else if(q==2)fz=-r;else fx=-r;
 Tr4GQuery room=tr4g_query(w,p->room,p->x,p->y-height-160,p->z);
 room=tr4g_query(w,room.room,p->x+fx,p->y-height-160,p->z+fz);
 Tr4GSample *out[]={left,right};for(int i=0;i<2;i++){
  Tr4GPlayer probe=*p;probe.room=(int16_t)room.room;
  *out[i]=sample(w,&probe,p->x+corners[q][i*2],p->z+corners[q][i*2+1],height);
  room=tr4g_query(w,room.room,p->x+corners[q][i*2],p->y-height-160,p->z+corners[q][i*2+1]);
 }
}
static int traversal_static_blocked(const Tr4GWorld *w,const Tr4GPlayer *p){
 if(static_blocked(w,p,p->room))return 1;
 if(p->room<0||(uint32_t)p->room>=w->nr)return 0;
 const Tr4GRoom *r=&w->rooms[p->room];for(uint32_t i=0;i<r->nneighbors;i++)if(static_blocked(w,p,r->neighbors[i]))return 1;
 return 0;
}
static int invalid_sample(Tr4GSample s,int down,int up,int ceiling){return s.floor>down||s.floor<up||s.ceiling>ceiling;}
static Tr4GContact contact_radius(const Tr4GWorld *w,const Tr4GPlayer *p,const Tr4GPlayer *old,int height,int down,int up,int ceiling,int flags,int r){
 Tr4GContact c={0};int quad=((uint16_t)(p->move_angle+8192))>>14;
 int fx=mul_shift(tr4g_sin(w,p->move_angle),r,14),fz=mul_shift(tr4g_cos(w,p->move_angle),r,14);
 const int corners[4][4]={{-r,r,r,r},{r,r,r,-r},{r,-r,-r,-r},{-r,-r,-r,r}};
 if(quad==0)fz=r;else if(quad==1)fx=r;else if(quad==2)fz=-r;else fx=-r;
 int lx=p->x+corners[quad][0],lz=p->z+corners[quad][1],rx=p->x+corners[quad][2],rz=p->z+corners[quad][3];
 c.mid=sample(w,p,p->x,p->z,height);
 /* 446284/446475 retain the room resolved by the centre for the front
    probe; side probes restart in the input room. This matters at water banks. */
 Tr4GPlayer front_probe=*p;Tr4GQuery center=tr4g_query(w,p->room,p->x,p->y-height-160,p->z);front_probe.room=(int16_t)center.room;
 c.front=sample(w,&front_probe,p->x+fx,p->z+fz,height);
 c.left=sample(w,p,lx,lz,height);c.right=sample(w,p,rx,rz,height);
 Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);
 if(q.floor<=p->y+512){c.tilt_x=q.tilt_x;c.tilt_z=q.tilt_z;}
 if(c.front.type==2||c.front.type==3){
  Tr4GQuery front_room=tr4g_query(w,front_probe.room,p->x+fx,p->y-height-160,p->z+fz);front_probe.room=(int16_t)front_room.room;
  Tr4GSample further=sample(w,&front_probe,p->x+fx*2,p->z+fz*2,height);
  if((flags&3)&&c.front.floor<c.mid.floor&&further.floor<c.front.floor&&c.front.floor<0)c.front.floor=-32767;
  else if((flags&4)&&c.front.floor>c.mid.floor)c.front.floor=512;
 }
 Tr4GSample *sides[]={&c.left,&c.right};for(int i=0;i<2;i++)if(sides[i]->type==2||sides[i]->type==3){if((flags&3)==1&&sides[i]->floor<0)sides[i]->floor=-32767;else if((flags&4)&&sides[i]->floor>0)sides[i]->floor=512;}
 if(c.mid.floor==TR_NO_HEIGHT||c.mid.floor-c.mid.ceiling<=0){c.sx=old->x-p->x;c.sy=old->y-p->y;c.sz=old->z-p->z;c.type=c.mid.floor==TR_NO_HEIGHT?1:32;return c;}
 if(c.mid.ceiling>=0){c.sy=c.mid.ceiling;c.type=8;}
 if(invalid_sample(c.front,down,up,ceiling)){
  c.type=1;if(c.front.type==3||c.front.type==4){c.sx=old->x-p->x;c.sz=old->z-p->z;}
  else if(quad==0||quad==2){c.sx=old->x-p->x;c.sz=grid_shift(p->z+fz,p->z);}
  else{c.sx=grid_shift(p->x+fx,p->x);c.sz=old->z-p->z;}return c;
 }
 if(c.front.ceiling==ceiling){c.sx=old->x-p->x;c.sy=old->y-p->y;c.sz=old->z-p->z;c.type=16;return c;}
 for(int i=0;i<2;i++)if(invalid_sample(*sides[i],down,up,ceiling)){
  c.type=i?4:2;if(sides[i]->type==4){c.sx=old->x-p->x;c.sz=old->z-p->z;}
  else if(quad==0||quad==2)c.sx=grid_shift(i?rx:lx,p->x+fx);else c.sz=grid_shift(i?rz:lz,p->z+fz);return c;
 }
 return c;
}
Tr4GContact tr4g_contact(const Tr4GWorld *w,const Tr4GPlayer *p,const Tr4GPlayer *old,int height,int down,int up,int ceiling,int flags){return contact_radius(w,p,old,height,down,up,ceiling,flags,100);}
static void shift_player(Tr4GPlayer *p,Tr4GContact *c){p->x+=c->sx;p->y+=c->sy;p->z+=c->sz;c->sx=c->sy=c->sz=0;}
static void animation_only(const Tr4GWorld *w,Tr4GPlayer *p,int a){p->animation=(int16_t)a;p->frame=w->animations[a].base;}
static int ceiling_stop(const Tr4GWorld *w,Tr4GPlayer *p,const Tr4GPlayer *old,Tr4GContact *c){
 if(c->type!=8&&c->type!=32)return 0;p->x=old->x;p->y=old->y;p->z=old->z;set_animation(w,p,11);p->speed=p->fall=0;p->gravity=0;p->blocked=1;return 1;
}
static int edge_deflect(Tr4GPlayer *p,Tr4GContact *c){
 if(c->type==1||c->type==16){shift_player(p,c);p->gravity=0;p->goal=2;p->speed=0;p->blocked=1;return 1;}
 if(c->type==2||c->type==4){shift_player(p,c);p->yaw=(int16_t)(p->yaw+(c->type==2?910:-910));}return 0;
}
static void collide_stop(const Tr4GWorld *w,Tr4GPlayer *p,const Tr4GPlayer *old,unsigned input){
 if(old->state==2||old->state==6||old->state==7||old->state==20){p->state=old->state;p->animation=old->animation;p->frame=old->frame;p->goal=(input&TR_LEFT)?7:(input&TR_RIGHT)?6:2;tr4g_animate(w,p);}
 else animation_only(w,p,11);
}
static int fallen(const Tr4GWorld *w,Tr4GPlayer *p,Tr4GContact *c,int threshold){
 if(c->mid.floor<=threshold)return 0;set_animation(w,p,34);p->gravity=1;p->fall=0;return 1;
}
static int slide(const Tr4GWorld *w,Tr4GPlayer *p,Tr4GContact *c){
 int x=c->tilt_x,z=c->tilt_z;if(abs(x)<=2&&abs(z)<=2)return 0;int direction=x>2?-16384:x< -2?16384:0;
 if(z>2&&z>abs(x))direction=-32768;else if(z< -2&&-z>abs(x))direction=0;
 shift_player(p,c);int diff=(int16_t)(direction-p->yaw),forward=diff>=-16384&&diff<=16384;
 if(p->state!=(forward?24:32)||p->slide_angle!=direction){set_animation(w,p,forward?70:104);p->yaw=(int16_t)(direction-(forward?0:32768));p->move_angle=p->slide_angle=(int16_t)direction;}
 return 1;
}
static int landing_damage(Tr4GPlayer *p){int d=p->fall-140;if(d>14)p->health=-1;else if(d>0)p->health=(int16_t)(p->health-1000*d*d/196);return p->health<=0;}
static void jump_deflect(const Tr4GWorld *w,Tr4GPlayer *p,Tr4GContact *c){
 shift_player(p,c);
 if(c->type==1||c->type==16){
  if(p->climb&&p->speed==2)return;
  if(c->mid.floor>512){set_animation(w,p,32);p->frame++;}else if(c->mid.floor<=128)set_animation(w,p,31);
  p->speed=(int16_t)(p->speed/4);p->move_angle=(int16_t)(p->move_angle+32768);if(p->fall<=0)p->fall=1;
 }else if(c->type==2||c->type==4)p->yaw=(int16_t)(p->yaw+(c->type==2?910:-910));
 else if(c->type==8){if(p->fall<=0)p->fall=1;}
 else if(c->type==32){p->x-=mul_shift(tr4g_sin(w,p->move_angle),100,14);p->z-=mul_shift(tr4g_cos(w,p->move_angle),100,14);p->speed=0;c->mid.floor=0;if(p->fall<=0)p->fall=16;}
}
#include "tr4_ground_collision.h"
#include "tr4_traversal.h"
static void player_collision(const Tr4GWorld *w,Tr4GPlayer *p,const Tr4GPlayer *old,unsigned input){
 if(p->state==105||p->state==106)p->ducked=1; /* 420db5 */
 if(p->state==52||p->state==53){
  int fast=p->state==53;p->move_angle=p->yaw;Tr4GContact c=tr4g_contact(w,p,old,762,32512,-384,192,0);jump_deflect(w,p,&c);
  if(c.mid.floor<=0&&p->fall>0){p->goal=(int16_t)(fast&&p->fall>133?8:2);p->fall=0;p->gravity=0;if(c.mid.floor!=TR_NO_HEIGHT)p->y+=c.mid.floor;}return;
 }
 if(p->state==87||p->state==97)return;
 if(p->state==88){
  /* Crawl-to-hang 421bf0 waits for animation 302 before probing the lip. */
  if(p->animation==302){
   p->y+=255;p->fall=512;p->move_angle=p->yaw;
   Tr4GContact c=contact_radius(w,p,old,870,32512,-384,192,0,100);
   int delta=c.front.floor-frame_bound(w,p,2),angle;
   Tr4GSample left,right;secondary_sides(w,p,870,100,&left,&right);
   if(delta<=0&&delta+512>=0&&abs(left.floor-right.floor)<60&&cardinal_yaw(p->yaw,6370,&angle)){
    set_animation(w,p,96);p->y+=c.front.floor-frame_bound(w,p,2);shift_player(p,&c);
    p->yaw=(int16_t)angle;p->gravity=1;p->speed=2;p->fall=1;p->gun_status=1;
   }
  }
  return;
 }
 if(p->state==39){p->move_angle=p->yaw;return;}
 /* UsePuzzle collision 428330 only queries contact through 428ad0;
    it does not shift Lara or replace her interaction animation. */
 if(p->state==43||p->state==89||p->state==98){p->move_angle=p->yaw;(void)tr4g_contact(w,p,old,762,384,-384,0,5);return;}
 if(traversal_collision(w,p,old,input))return;
 if(extra_ground_collision(w,p,old,input))return;
 int state=p->state;if(state!=15&&state!=9)p->move_angle=p->yaw;
 /* Root 428580/428610: these airborne states must not fall through to
    grounded collision, which clears gravity and freezes the slide exit. */
 if(state==25||state==29){
  p->move_angle=(int16_t)(p->yaw+32768);
  Tr4GContact c=tr4g_contact(w,p,old,762,32512,-384,192,0);jump_deflect(w,p,&c);
  if(c.mid.floor<=0&&p->fall>0){p->goal=landing_damage(p)?8:2;p->fall=0;p->gravity=0;if(c.mid.floor!=TR_NO_HEIGHT)p->y+=c.mid.floor;}return;
 }
 if(state==12){Tr4GContact c=tr4g_contact(w,p,old,762,384,-384,0,5);shift_player(p,&c);if(c.mid.floor>=-256&&c.mid.floor<=256)p->y+=c.mid.floor;return;}
 if(state==15){p->gravity=0;p->fall=0;Tr4GContact c=tr4g_contact(w,p,old,762,32512,-32512,0,0);if(fallen(w,p,&c,384))return;if(c.mid.ceiling> -100){set_animation(w,p,11);p->speed=0;p->x=old->x;p->y=old->y;p->z=old->z;}if(c.mid.floor> -256&&c.mid.floor<256)p->y+=c.mid.floor;return;}
 if(state==3||state==28||state==9||state==11){
  if(state==11)p->gravity=1;
  if(state!=9&&p->speed<0)p->move_angle=(int16_t)(p->yaw+32768);
  Tr4GContact c=tr4g_contact(w,p,old,state==28?870:762,32512,state==11?0:-384,192,0);
  if((state==28||state==11)&&grab_ledge(w,p,&c,input,state==28))return;
  if(state==28){shift_player(p,&c);if(c.type==32||c.type==8||c.type==16||c.mid.ceiling>=0)p->fall=1;
   if(c.type)p->speed=(int16_t)(p->speed>0?2:-2);
   else if(p->fall< -70){if((input&TR_FORWARD)&&p->speed<5)p->speed++;else if((input&TR_BACK)&&p->speed> -5)p->speed-=2;}
  }else if(state==9||state==11){if(c.type==1||c.type==16)shift_player(p,&c);else jump_deflect(w,p,&c);}
  else {jump_deflect(w,p,&c);if(p->speed<0)p->move_angle=p->yaw;}
  if(state==9){p->gravity=1;if(c.mid.floor<=0){if(landing_damage(p))p->goal=8;else {animation_only(w,p,24);p->state=p->goal=2;}p->fall=0;p->gravity=0;if(c.mid.floor!=TR_NO_HEIGHT)p->y+=c.mid.floor;}return;}
  if(state==11){c=tr4g_contact(w,p,old,762,32512,0,192,0);shift_player(p,&c);if(c.mid.floor<=0&&p->fall>0){p->goal=landing_damage(p)?8:2;if(p->goal==8)return;p->fall=0;p->gravity=0;if(c.mid.floor!=TR_NO_HEIGHT)p->y+=c.mid.floor;}return;}
  if(c.mid.floor<=0&&p->fall>0){p->goal=landing_damage(p)?8:state!=28&&(input&TR_FORWARD)&&!(input&TR_WALK)?1:2;p->fall=0;p->gravity=0;if(c.mid.floor!=TR_NO_HEIGHT)p->y+=c.mid.floor;if(state!=28){p->speed=0;tr4g_animate(w,p);}}
  return;
 }
 if(state==24||state==32){p->move_angle=(int16_t)(p->yaw+(state==32?32768:0));Tr4GContact c=tr4g_contact(w,p,old,762,32512,-512,0,0);if(ceiling_stop(w,p,old,&c))return;edge_deflect(p,&c);if(c.mid.floor>200){set_animation(w,p,state==24?34:93);p->gravity=1;p->fall=0;return;}slide(w,p,&c);p->y+=c.mid.floor;if(abs(c.tilt_x)<=2&&abs(c.tilt_z)<=2)p->goal=2;return;}
 int walking=state==0,running=state==1||state==65,turning=state==6||state==7;
 p->gravity=0;p->fall=0;
 Tr4GContact c=tr4g_contact(w,p,old,762,running?32512:384,-384,0,walking?13:running?1:5);
 if(ceiling_stop(w,p,old,&c))return;
 if(walking||running){
  if(try_vault(w,p,&c,input))return;
  if(edge_deflect(p,&c)){
   if(walking){if(p->frame>=29&&p->frame<=47)animation_only(w,p,3);else if((p->frame>=22&&p->frame<=28)||(p->frame>=48&&p->frame<=57))animation_only(w,p,2);else collide_stop(w,p,old,input);}
   else if(state==65){p->roll=0;if((c.front.type==0||c.front.type==4)&&c.front.floor< -640){p->state=12;if(p->frame>=0&&p->frame<=21){animation_only(w,p,p->frame<10?53:54);return;}}collide_stop(w,p,old,input);}
   else {p->roll=0;int x=p->x+mul_shift(tr4g_sin(w,p->yaw),256,14),z=p->z+mul_shift(tr4g_cos(w,p->yaw),256,14);Tr4GQuery wall=tr4g_query(w,p->room,x,p->y-640,z);
    if(p->animation!=6&&(!wall.valid||wall.floor<p->y-640||wall.ceiling>p->y-640)){if(p->frame>=0&&p->frame<=21){int a=p->frame<10?53:54;set_animation(w,p,a);p->state=12;}return;}collide_stop(w,p,old,input);}
  }
 }
 if(state!=65&&fallen(w,p,&c,turning?100:384))return;
 if(walking&&c.mid.floor>128){if(c.front.floor!=TR_NO_HEIGHT&&c.front.floor>128)animation_only(w,p,p->frame>=28&&p->frame<=45?59:60);else c.mid.floor=0;}
 if((walking||running)&&c.mid.floor>=-384&&c.mid.floor< -128){
  if(state==65||(c.front.floor>=-384&&c.front.floor< -128))animation_only(w,p,walking?(p->frame>=27&&p->frame<=44?58:57):(p->frame>=3&&p->frame<=14?56:55));else c.mid.floor=0;
 }
 if(state!=65&&slide(w,p,&c))return;
 if(state==24||state==32)p->goal=2;
 if(!walking&&!running&&!turning)shift_player(p,&c);
 if(c.mid.floor!=TR_NO_HEIGHT)p->y+=running&&c.mid.floor>=50?50:c.mid.floor;
}
