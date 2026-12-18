/* ShivaControl 467070: state decisions isolated for executable comparison. */
typedef struct {int state,goal,flags,max_turn,mood,ahead,bite,distance,hit,touch,first,back_clear,angle,pitch,damage,blood,smoke;uint32_t mesh,random;} Tr3Shiva;
static void tr3_shiva_decide(Tr3Shiva *s){
 s->damage=s->blood=s->smoke=0;if(s->state!=4)s->mesh=0xffffffff;
 switch(s->state){
 case 4:s->max_turn=0;if(!s->flags){s->mesh=s->mesh*2+1;s->flags=1;s->smoke=1;}else s->flags=(int16_t)(s->flags-1);if(s->mesh==0x7fffffff){s->goal=0;s->flags=-45;}break;
 case 0:
  if(s->flags<0){s->flags++;s->smoke=2;break;}if(s->flags==1)s->flags=0;s->max_turn=0;
  if(s->mood==2){s->goal=!s->flags && s->back_clear?8:2;break;}
  if(!s->mood){if(tr3_nav_random(&s->random)<1024)s->goal=1;break;}
  if(s->bite && s->distance<1638400){s->goal=5;s->flags=0;}else if(s->bite && s->distance<1863225){s->goal=7;s->flags=0;}else if(s->hit && s->ahead){s->flags=4;s->goal=2;}else s->goal=1;break;
 case 1:s->max_turn=728;if(s->mood==2 || !s->mood)s->goal=0;else if(s->bite && s->distance<1863225){s->goal=0;s->flags=0;}else if(s->hit){s->flags=4;s->goal=3;}break;
 case 2:s->max_turn=0;if(s->hit || s->mood==2)s->flags=4;
  if((s->bite && s->distance<1863225) || (s->first && !s->flags) || !s->ahead){s->goal=0;s->flags=0;}else if(s->flags)s->goal=2;
  if(s->first && s->flags>1)s->flags-=2;break;
 case 3:s->max_turn=728;if(s->hit)s->flags=4;
  if((s->bite && s->distance<1638400) || (s->first && !s->flags)){s->goal=1;s->flags=0;}else if(s->flags)s->goal=3;
  if(s->first)s->flags=0;break;
 case 8:s->max_turn=728;if((s->ahead && s->distance<1863225) || (s->first && !s->flags))s->goal=0;else if(s->hit){s->flags=4;s->goal=0;}break;
 case 5:case 7:s->max_turn=728;if(!s->flags && (s->touch&0x2402400)){s->damage=s->state==5?150:180;s->blood=(s->touch&0x2400000)?22:13;s->flags=1;}break;
 case 6:s->max_turn=0;break;
 }
}
static void world_shiva_smoke(Tr3Home *h,int x,int y,int z,int glow);
#include "../../effects/tr3_home_shiva_explosion.h"
static void creature_point(Tr3Home *h,const Tr3HomeItem *p,int joint,int x,int y,int z,int point[3]);
static void world_shiva_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c || (!c->enabled && !creature_enable_jungle(h,c,0)))return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,70);if(!model)return;p->status=1;int turn=0,head=0,joint0=0,joint1=0,alive=h->health>0;
 if(p->health<=0){if(p->state!=9){p->animation=tr3_u16(model+16)+22;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=9;}}
 else{
  p->box=creature_box(h->level,p->room,p->x,p->z);int eb=creature_box(h->level,h->room,h->x,h->z),zone=tr3_nav_zone(h->level,&c->lot,w->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,w->flipped,eb);
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={h->x,h->y,h->z,h->yaw,eb,h->health,0};
  int move=h->motion_valid?h->motion_angle:h->yaw,dx=h->x-p->x+((14*h->speed*sine(move))>>14),dz=h->z-p->z+((14*h->speed*sine(move+16384))>>14),angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384;
  tr3_creature_mood_policy(h->level,&c->lot,c->nodes,w->flipped,&a,&e,&c->mood,zone,ez,&w->control_random,c->target,c->alerted && zone!=ez);if(c->mood==2){c->target[0]=h->x;c->target[2]=h->z;}
  turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
  int room=p->room;Sector back=creature_sector(h,&room,p->x-((1024*sine(p->yaw))>>14),p->y,p->z-((1024*sine(p->yaw+16384))>>14));int box=creature_box(h->level,room,p->x-((1024*sine(p->yaw))>>14),p->z-((1024*sine(p->yaw+16384))>>14));(void)back;
  const uint8_t *an=h->level->animations.data+32*p->animation;
  int angles[2];gun_angles(dx,h->y-p->y,dz,angles);
  Tr3Shiva s={.state=p->state,.goal=p->goal,.flags=c->flags,.max_turn=c->max_turn,.mood=c->mood,.ahead=ahead,.bite=ahead && h->health>0 && abs(h->y-p->y)<=512,.distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz,.hit=p->hit,.touch=p->touch,.first=p->frame==tr3_i16(an+16),.back_clear=(unsigned)box<h->level->boxes.count && !(tr3_u16(h->level->boxes.data+8*box+6)&0x8000),.angle=angle,.pitch=angles[1],.mesh=(uint32_t)p->visual_active,.random=w->control_random};
  tr3_shiva_decide(&s);p->goal=s.goal;c->flags=s.flags;c->max_turn=s.max_turn;p->visual_active=(int)s.mesh;w->control_random=s.random;
  if(ahead){head=angle;if(p->state==5){joint0=angle;joint1=angles[1];}}if(p->state==7){joint0=head=angle;joint1=angles[1]>0?angles[1]:0;}if(p->state==6)head=0;
  if(s.smoke==1){if(s.mesh==1)w->shiva_effect_joint=0;int point[3];creature_point(h,p,w->shiva_effect_joint++,0,0,256,point);tr3_home_shiva_explosion(h,point[0],point[1],point[2],2,0);world_shiva_smoke(h,point[0],point[1],point[2],1);}
  if(s.mesh==0x7fffffff && p->state==4)w->shiva_effect_joint=0;
  if(s.smoke==2){int z=p->z+(tr3_nav_random(&w->control_random)&1535)-768,y=-(tr3_nav_random(&w->control_random)&1535),x=p->x+(tr3_nav_random(&w->control_random)&1535)-768;world_shiva_smoke(h,x,y,z,1);}
  if(s.damage){h->health=(int16_t)(h->health-s.damage);h->hit=1;creature_blood(h,p,s.blood,0,0,920);world_sound(h,318,p->room,p->x,p->y,p->z,0);}
  if(p->state==6){int f=p->frame-tr3_i16(an+16);if(f==10 || f==21 || f==33){creature_blood(h,p,22,0,0,920);creature_blood(h,p,13,0,0,920);}}
 }
 if(alive && h->health<=0){p->animation=tr3_u16(model+16)+18;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=6;const uint8_t *extra=tr3_model(h->level,13);if(extra){set_anim(h,tr3_u16(extra+16),-1);h->state=0;h->goal=2;h->x=p->x;h->y=p->y;h->z=p->z;h->yaw=p->yaw;h->pitch=p->pitch;h->roll=p->roll;h->room=p->room;h->speed=h->fall=h->gravity=0;advance(h);h->health=h->air=-1;h->hands_busy=1;w->shiva_lara_extra=1;w->pistols.status=1;w->gun_type=0;}return;}
 int wanted[]={joint0,joint1,head-joint0,0};for(int i=0;i<4;i++){int delta=(int16_t)(wanted[i]-p->item_flags[i]);p->item_flags[i]+=delta>910?910:delta< -910?-910:delta;if(p->item_flags[i]>12288)p->item_flags[i]=12288;if(p->item_flags[i]< -12288)p->item_flags[i]=-12288;}
 creature_move(h,c,turn);if(p->status==2){p->health=-16384;p->flags|=0x100;if(c->carried>=0){Tr3HomeItem *q=w->items+c->carried;q->x=(p->x&~511)|512;q->z=(p->z&~511)|512;q->room=p->room;int room=q->room;q->y=creature_sector(h,&room,q->x,p->y,q->z).floor;q->status=0;world_link_room(w,q);c->carried=-1;}}
}
static void world_shiva_smoke(Tr3Home *h,int x,int y,int z,int glow){
 if(abs(h->x-x)>16384 || abs(h->z-z)>16384)return;HomeWorld *w=h->level->home_world;uint32_t *rng=&w->control_random;Tr3Spark s={0};
#define R() tr3_nav_random(rng)
 s.on=1;s.sr=s.sg=s.sb=glow?0:144;s.dr=s.dg=glow?192:64;s.db=glow?208:64;s.fade=8;s.fade_black=64;s.life=s.start_life=(R()&31)+96;s.blend=glow?2:3;s.dynamic=255;
 s.x=x+(R()&31)-16;s.y=y+(R()&31)-16;s.z=z+(R()&31)-16;s.vx=((R()&4095)-2048)>>2;s.vy=(R()&255)-128;s.vz=((R()&4095)-2048)>>2;
 s.friction=glow?20:6;if(glow){s.vy>>=4;s.y+=32;}s.flags=0x21a;s.rotation=R()&4095;int negative=R()&1,speed=(R()&15)+16;s.rotation_speed=negative?-speed:speed;s.scalar=3;
 for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *p=h->level->sequences.data+8*i;if(tr3_u32(p)==296){s.sprite=(uint8_t)tr3_i16(p+6);break;}}
 if(!glow){s.gravity=-3-(R()&3);s.max_y=-4-(R()&3);}int size=(R()&31)+128;s.dw=(uint8_t)size;s.sw=s.width=(uint8_t)(size>>2);size+=(R()&31)+32;s.dh=(uint8_t)size;s.sh=s.height=(uint8_t)(size>>3);
#undef R
 if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
}
void tr3_home_shiva_pose(Tr3Home *h,unsigned index,int out[5]){HomeWorld *w=h->level->home_world;Tr3HomeItem *p=w->items+index;if(p->health<=0 && p->status!=1 && p->visual_active){p->visual_active=(int)((uint32_t)p->visual_active>>1);int point[3];creature_point(h,p,w->shiva_effect_joint++,0,0,256,point);world_shiva_smoke(h,point[0],point[1],point[2],1);}out[0]=p->visual_active;for(int i=0;i<4;i++)out[1+i]=p->item_flags[i];}
