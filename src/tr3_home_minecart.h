#include "tr3_minecart.h"
/* Reuse saved item fields; no snapshot layout change. health is the cart's
   flags, not damage; item_flags hold fixed speed/turn centre/turn angle. */
static Tr3Minecart minecart_read(const Tr3HomeItem *p){return (Tr3Minecart){p->item_flags[0],p->timer,p->other_room,p->item_flags[1],p->item_flags[2],p->item_flags[3],p->age,p->required,p->open,p->health,p->fall};}
static void minecart_write(Tr3HomeItem *p,const Tr3Minecart *c){p->item_flags[0]=c->velocity;p->timer=c->floor;p->other_room=c->front;p->item_flags[1]=c->cx;p->item_flags[2]=c->cz;p->item_flags[3]=c->angle;p->age=c->start_yaw;p->required=c->fall;p->open=c->slope;p->health=c->flags;p->fall=c->cooldown;}
typedef struct {Tr3Home *h;Tr3HomeItem *p;} MinecartHeight;
static int minecart_height(void *user,int side,int forward){MinecartHeight *v=user;Tr3HomeItem *p=v->p;int x=p->x+((forward*sine(p->yaw)+side*sine(p->yaw+16384))>>14),z=p->z+((forward*sine(p->yaw+16384)-side*sine(p->yaw))>>14),y=p->y+((side*sine(p->roll))>>14)-((forward*sine(p->pitch))>>14);Tr3Home at=*v->h;at.room=p->room;return actor_sector(&at,x,y,z).floor;}
static int minecart_track(Tr3Home *h,Tr3HomeItem *p){
 const Tr3Level *l=h->level;const uint8_t *s=world_sector(l,p->room,p->x,p->z);for(unsigned hops=0;s && s[4]!=255 && hops<l->room_count;hops++)s=world_sector(l,s[4],p->x,p->z);if(!s || world_closed(l,s))return 0;
 unsigned at=tr3_u16(s);int flags=0;while(at && at<l->floors.count){unsigned cmd=tr3_u16(l->floors.data+2*at++),kind=cmd&31;if(kind==20)flags|=128;else if(kind==21)flags|=256;else if(kind==4){at++;if(((cmd>>8)&63)>=2 && ((cmd>>8)&63)<=4)at++;while(at<l->floors.count){unsigned a=tr3_u16(l->floors.data+2*at++);if(((a>>10)&31)==1 && at<l->floors.count)a=tr3_u16(l->floors.data+2*at++);if(a&32768)break;}}else if(kind==1 || kind==2 || kind==3 || (kind>=7 && kind<=18))at++;if(cmd&32768)break;}return flags;
}
static int minecart_exit(Tr3Home *h,Tr3HomeItem *p,int side){int yaw=(int16_t)(p->yaw+(side<0?16384:-16384)),x=p->x-((330*sine(yaw))>>14),z=p->z-((330*sine(yaw+16384))>>14);Tr3Home at=*h;at.room=p->room;Sector s=actor_sector(&at,x,p->y,z);return s.type!=2 && s.type!=3 && s.floor!=-32512 && abs(s.floor-p->y)<=512 && s.ceiling-p->y<=-762 && s.floor-s.ceiling>=762;}
static int minecart_front(Tr3Home *h,Tr3HomeItem *p){Tr3Home at=*h;at.room=p->room;Sector s=actor_sector(&at,p->x+((512*sine(p->yaw))>>14),p->y-762,p->z+((512*sine(p->yaw+16384))>>14));return (int16_t)(s.floor==-32512?s.floor:s.floor-p->y);}
static void minecart_blood(Tr3Home *h,int room,int x,int y,int z,int yaw){
 HomeWorld *w=h->level->home_world;for(int i=0;i<3;i++){int point[3];point[2]=z+256-((tr3_nav_random(&w->control_random)*512)>>15);point[1]=y+256-((tr3_nav_random(&w->control_random)*512)>>15);point[0]=x+256-((tr3_nav_random(&w->control_random)*512)>>15);creature_blood_point(h,room,point,yaw);}
}
static void minecart_collisions(Tr3Home *h,Tr3HomeItem *p,int base){
 HomeWorld *w=h->level->home_world;for(unsigned i=0;i<w->count;i++){Tr3HomeItem *q=w->items+i;if(q==p || q->status==3 || (q->object!=350 && !monkey_creature(w,i)))continue;int nearby=q->room==p->room;const Tr3Room *r=h->level->rooms+p->room;for(unsigned j=0;j<r->portals.count;j++)if(tr3_u16(r->portals.data+32*j)==q->room)nearby=1;if(!nearby || abs(p->x-q->x)>=2048 || abs(p->y-q->y)>=2048 || abs(p->z-q->z)>=2048)continue;
  Tr3Home at=*h;at.x=p->x;at.y=p->y;at.z=p->z;at.animation=p->animation;at.frame=p->frame;if(!creature_bounds(&at,q,256))continue;
  if(q->object==350){if(q->frame!=tr3_i16(h->level->animations.data+32*q->animation+16) || h->state!=18 || h->animation!=base+6)continue;int frame=h->frame-tr3_i16(anim(h)+16);if(frame<12 || frame>22)continue;world_sound(h,220,q->room,q->x,q->y,q->z,2);at.x=q->x;at.y=q->y;at.z=q->z;at.room=q->room;world_triggers_kind(&at,at.room,1);q->frame++;}
  else if(q->status!=2){minecart_blood(h,q->room,q->x,p->y-256,q->z,p->yaw);q->health=0;}
 }
}
static void minecart_rider_decide(Tr3Home *h,Tr3HomeItem *p,Tr3Minecart *c,unsigned keys,int base){
 HomeWorld *w=h->level->home_world;int offset=h->animation-base,frame=h->frame-tr3_i16(anim(h)+16);
 switch(h->state){
 case 0:if(offset==5 && frame==20 && !c->flags)c->flags|=1;break;
 case 1:if(offset==7){if(frame==20 && (c->flags&1))c->flags&=~1;h->goal=(c->flags&8)?3:2;}break;
 case 2:case 3:if(offset==(h->state==2?1:47) && h->frame==tr3_i16(anim(h)+18)){int joint[12];tr3_home_visual_joint(h,2,0,joint);h->x=(int)(((int64_t)joint[1]*640+joint[3])>>14);h->y=(int)(((int64_t)joint[5]*640+joint[7])>>14);h->z=(int)(((int64_t)joint[9]*640+joint[11])>>14);h->yaw=(int16_t)(p->yaw+(h->state==2?16384:-16384));h->pitch=h->roll=0;set_anim(h,11,-1);h->state=h->goal=2;h->hands_busy=0;w->course.vehicle=-1;}break;
 case 4:if(!(c->flags&16)){world_sound(h,211,p->room,p->x,p->y,p->z,2);c->flags|=16;c->cooldown=64;}
  if((keys&TR3_ROLL) && (c->flags&32)){if((keys&TR3_LEFT) && minecart_exit(h,p,-1)){h->goal=1;c->flags&=~8;}else if((keys&TR3_RIGHT) && minecart_exit(h,p,1)){h->goal=1;c->flags|=8;}}
  if(keys&TR3_CROUCH)h->goal=5;else if(c->velocity>32)h->goal=6;break;
 case 5:if(keys&TR3_ACTION)h->goal=18;else if(keys&TR3_JUMP)h->goal=11;else if(!(keys&TR3_CROUCH))h->goal=4;break;
 case 6:case 12:case 13:
  if(keys&TR3_ACTION)h->goal=18;else if(keys&TR3_CROUCH)h->goal=5;else if(keys&TR3_JUMP)h->goal=11;
  else if(h->state==12){if(c->slope> -128)h->goal=6;}else if(h->state==13){if(c->slope<128)h->goal=6;}
  else if(c->velocity==32 || (c->flags&32))h->goal=4;else if(c->slope< -128)h->goal=12;else if(c->slope>128)h->goal=13;else if(keys&TR3_LEFT)h->goal=9;else if(keys&TR3_RIGHT)h->goal=7;break;
 case 7:case 9:if(keys&TR3_ACTION)h->goal=18;else if(keys&TR3_CROUCH)h->goal=5;else if(keys&TR3_JUMP)h->goal=11;if(!(keys&(h->state==9?TR3_LEFT:TR3_RIGHT)))h->goal=6;break;
 case 11:h->goal=19;break;
 case 18:h->goal=6;break;
 case 19:if(keys&TR3_CROUCH){h->goal=5;world_sound_stop(h,219);}else if((keys&TR3_JUMP) && !(c->flags&32)){c->velocity-=1536;world_sound(h,219,h->room,h->x,h->y,h->z,2);}else{h->goal=6;world_sound_stop(h,219);}break;
 case 14:{int front=minecart_front(h,p);if(front> -256 && front<256){if(!((w->statistics.ticks*4)&7))world_sound(h,202,p->room,p->x,p->y,p->z,2);p->x+=(128*sine(p->yaw))>>14;p->z+=(128*sine(p->yaw+16384))>>14;}else if(offset==30){c->flags|=64;h->health=-1;}break;}
 case 17:if(h->health<=0 && h->frame==tr3_i16(h->level->animations.data+32*(base+34)+16)+28){c->flags=(c->flags&~16)|64;p->speed=c->velocity=0;}break;
 }
}
static int world_minecart_step(Tr3Home *h,unsigned keys){
 HomeWorld *w=h->level->home_world;if(!w || w->course.vehicle<0)return 0;Tr3HomeItem *p=w->items+w->course.vehicle;if(p->object!=17)return 0;const uint8_t *rider=tr3_model(h->level,11),*cart=tr3_model(h->level,17);if(!rider || !cart)return 1;int base=tr3_u16(rider+16);Tr3Minecart c=minecart_read(p);
 minecart_rider_decide(h,p,&c,keys,base);
 if(w->course.vehicle>=0 && !(c.flags&64)){Tr3HomeItem pose;quad_rider_copy(h,&pose,1);world_animate(h->level,&pose);quad_rider_copy(h,&pose,0);p->animation=tr3_u16(cart+16)+h->animation-base;p->frame=h->frame-tr3_i16(anim(h)+16)+tr3_i16(h->level->animations.data+32*p->animation+16);}
 if(h->state!=14 && h->state!=16 && h->health>0){
  if(p->roll>4096 || p->roll< -4096){set_anim(h,base+31,-1);h->state=h->goal=14;c.flags=(c.flags&~16)|160;p->speed=c.velocity=0;}
  else{int front=minecart_front(h,p);if(front< -512){set_anim(h,base+23,-1);h->state=h->goal=16;c.flags=(c.flags&~16)|160;p->speed=c.velocity=0;h->health=-1;}
   else{HomeContact coll={0};coll.radius=100;coll.quadrant=((uint16_t)(p->yaw+8192))>>14;if(h->state!=5 && h->state!=17 && contact_statics(h,&coll,p->x,p->y,p->z,p->room,768)){set_anim(h,base+34,-1);h->state=h->goal=17;int damage=((uint16_t)c.velocity>>11)*25;if(damage<20)damage=20;h->health=(int16_t)(h->health-damage);minecart_blood(h,h->room,h->x,h->y-768,h->z,p->yaw);}
    else{if(front>576 && !c.fall)c.fall=-1024;minecart_collisions(h,p,base);}}
  }
 }
 if(c.flags&16){int oldfall=c.fall;MinecartHeight ctx={h,p};tr3_minecart_dynamics(&c,&p->x,&p->y,&p->z,&p->yaw,&p->pitch,&p->roll,&p->speed,p->box,minecart_height,&ctx,sine,tr3_minecart_angle);
  if(p->speed){int fast=(int16_t)(c.velocity>>8)>=32;world_sound_stop(h,fast?210:209);if(oldfall)world_sound_stop(h,fast?209:210);else world_sound(h,fast?209:210,p->room,p->x,p->y,p->z,fast?((unsigned)p->speed<<15)+0x1000006u:2);if(oldfall>0 && !c.fall)world_sound(h,202,p->room,p->x,p->y,p->z,2);}
 }
 if(w->course.vehicle>=0){h->x=p->x;h->y=p->y;h->z=p->z;h->yaw=p->yaw;h->pitch=p->pitch;h->roll=p->roll;h->water=h->gravity=h->speed=h->fall=0;h->hands_busy=1;}
 Tr3Home at=*h;at.room=p->room;Sector s=actor_sector(&at,p->x,p->y,p->z);p->room=s.room;world_link_room(w,p);if(w->course.vehicle>=0)h->room=p->room;at.x=p->x;at.y=p->y;at.z=p->z;at.room=p->room;world_triggers_kind(&at,p->room,0);h->switch_track=at.switch_track;p->box=minecart_track(h,p);minecart_write(p,&c);
 int camera[]={0,h->state==16?-4550:-8190,h->state==16?4096:2048,10,0};memcpy(h->camera_control,camera,sizeof camera);h->camera_control_valid=1;return w->course.vehicle>=0;
}
static void world_minecart_mount(Tr3Home *h,unsigned keys,int ox,int oy,int oz){
 HomeWorld *w=h->level->home_world;if(!w || h->health<0 || w->course.vehicle>=0)return;const uint8_t *m=tr3_model(h->level,11);if(!m)return;HomeContact coll={0};coll.radius=100;coll.old[0]=ox;coll.old[1]=oy;coll.old[2]=oz;
 for(unsigned i=0;i<w->count;i++){Tr3HomeItem *p=w->items+i;if(p->object!=17 || p->status==3 || abs(h->x-p->x)>=4096 || abs(h->z-p->z)>=4096 || abs(h->y-p->y)>=4096)continue;int near=p->room==h->room;const Tr3Room *r=h->level->rooms+h->room;for(unsigned j=0;j<r->portals.count;j++)if(tr3_u16(r->portals.data+32*j)==p->room)near=1;if(!near || !creature_bounds(h,p,100) || !creature_touch(h,p))continue;int dx=h->x-p->x,dz=h->z-p->z;Tr3Home at=*h;at.room=p->room;Sector s=actor_sector(&at,p->x,p->y,p->z);
  if(!(keys&TR3_ACTION) || h->hands_busy || h->gravity || dx*dx+dz*dz>200000 || s.floor< -32000){creature_push_spaz(h,p,&coll,0);continue;}
  if(w->gun_type==9){world_flare_spawn(h,0);w->flare.mesh=w->flare.control=0;w->gun_type=w->gun_request=0;}
  int angle=(int16_t)(tr3_minecart_angle(h->z-p->z,h->x-p->x)-p->yaw);w->course.vehicle=i;set_anim(h,tr3_u16(m+16)+(angle> -8190 && angle<24570?46:0),-1);h->state=h->goal=0;h->x=p->x;h->y=p->y;h->z=p->z;h->room=p->room;h->yaw=p->yaw;h->pitch=p->pitch;h->roll=p->roll;h->hands_busy=1;h->speed=h->fall=h->gravity=h->water=0;p->health=p->item_flags[0]=p->required=p->open=0;h->switch_track=12;return;
 }
}
int tr3_home_minecart_pick(Tr3Home *h){HomeWorld *w=h->level->home_world;return w && w->course.vehicle>=0 && w->items[w->course.vehicle].object==17 && (w->items[w->course.vehicle].health&1);}
