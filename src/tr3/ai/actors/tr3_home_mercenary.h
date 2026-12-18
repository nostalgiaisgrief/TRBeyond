#include "tr3_mercenary.h"
#include "tr3_smp.h"
static int london_lara_visible(Tr3Home *h,Tr3HomeItem *p,int angle,int distance);
static int mercenary_targetable(Tr3Home *h,const Tr3HomeItem *p,const Tr3HomeItem *q,int ahead,int distance,int present){
 if(!present || q->health<=0 || !ahead || distance>=0x4000000)return 0;
 if(q->object){HomeCreature *c=monkey_creature(h->level->home_world,(int)(q-((HomeWorld *)h->level->home_world)->items));if(!c || !c->enabled)return 0;}
 const uint8_t *a=world_item_frame(h->level,p),*b=world_item_frame(h->level,q);
 int from[]={p->x,p->y+((3*tr3_i16(a+4)+tr3_i16(a+6))>>2),p->z},to[]={q->x,q->y+((3*tr3_i16(b+4)+tr3_i16(b+6))>>2),q->z};
 return gun_los(h,from,to,p->room,q->room);
}
/* ShotLara shell and smoke construction 45b935..45ba77. */
static void mercenary_shot_effects(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;p->age=3;
 int n=tr3_effect_slot_create(&w->effects);if(n<0)return;
 w->effects.object[n]=366;Tr3GunShell *s=w->shells+n;int point[3];creature_point(h,p,((p->object==56 || p->object==39) || p->object==61)?13:7,0,((p->object==56 || p->object==39) || p->object==61)?40:75,((p->object==56 || p->object==39) || p->object==61)?10:16,point);
 if(p->object==64)creature_point(h,p,2,w->security_barrel==5?27:-28,-8,-133,point);
 memset(s,0,sizeof *s);s->x=point[0];s->y=point[1];s->z=point[2];s->room=(int16_t)p->room;
 s->roll=(int16_t)tr3_nav_random(&w->control_random);s->speed=(tr3_nav_random(&w->control_random)&31)+16;s->fall=-48-(tr3_nav_random(&w->control_random)&7);s->object=366;
 const uint8_t *m=tr3_model(h->level,366);s->frame=m?tr3_u16(m+6):0;s->shade=0x4210;s->bounces=1;s->direction=(int16_t)(p->yaw+(tr3_nav_random(&w->control_random)&4095)-0x4800);w->shell_alive[n]=1;
 creature_point(h,p,((p->object==56 || p->object==39) || p->object==61)?13:7,0,((p->object==56 || p->object==39) || p->object==61)?120:225,((p->object==56 || p->object==39) || p->object==61)?30:48,point);if(p->object==64)creature_point(h,p,2,w->security_barrel==5?83:-82,-22,-397,point);Tr3Spark smoke;tr3_gun_smoke(&smoke,&w->control_random,point,32,(h->level->rooms[p->room].flags&32)!=0);gun_spark(h,&smoke);
}
static void world_mercenary_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,p->object);if(!model)return;
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;if(p->status==3)p->status=1;
 int turn=0,tilt=0,joints[3]={0};
 if(p->age){int light[7];creature_point(h,p,7,0,300,64,light);light[3]=p->age*2+8;light[4]=24;light[5]=16;light[6]=4;if(h->light_sink)h->light_sink(h->sound_user,light);}
 if(p->health<=0){
  if(p->state!=7){p->animation=tr3_u16(model+16)+19;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=7;c->flags=!(tr3_nav_random(&w->control_random)&3);}
  else if(p->object==40 && c->flags){int frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16);if(frame>3 && frame<31 && !(p->frame&3)){
   Tr3HomeItem lara=creature_lara_item(h);lara.health=h->health;lara.speed=h->speed;int move=h->motion_valid?h->motion_angle:h->yaw,dx=h->x-p->x+((14*h->speed*sine(move))>>14),dz=h->z-p->z+((14*h->speed*sine(move+16384))>>14),yaw=tr3_angle(dz,dx),angle=(int16_t)(yaw-p->yaw),distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
   joints[0]=joints[2]=angle;Tr3EnemyShot shot={.distance=distance,.speed=h->speed,.angle=(int16_t)(yaw-h->yaw-32768),.targetable=mercenary_targetable(h,p,&lara,angle> -16384 && angle<16384,distance,1),.random=w->control_random};tr3_enemy_shot(&shot);w->control_random=shot.random;mercenary_shot_effects(h,p);
   /* Original death burst passes zero damage: no hit/miss blood or ricochet. */
   int from[]={p->x,p->y-768,p->z,p->room},to[]={h->x,h->y-768,h->z,h->room};gun_clip(h,from,to);bullet_smash(h,from,to);world_sound(h,72,p->room,p->x,p->y,p->z,0x6000);
  }}
 }else{
  p->box=creature_box(h->level,p->room,p->x,p->z);
  if(c->ai)monkey_target(h,c);
  else if(c->hurt || p->object==40)c->enemy=-1;
  else{
   c->enemy=-2;int best=INT32_MAX;
   for(int i=0;i<5;i++){int slot=w->lot_slots[i]-1;if(slot<0)continue;int j=w->creatures[slot].index;if(j<0 || j==index)continue;Tr3HomeItem *q=w->items+j;if(!q->object || q->object==37)continue;
    int dx=q->x-p->x,dz=q->z-p->z,d=(int32_t)((uint32_t)dx*dx+(uint32_t)dz*dz);if(d<best){best=d;c->enemy=j;}
   }
  }
  Tr3HomeItem lara={.object=0,.x=h->x,.y=h->y,.z=h->z,.yaw=h->yaw,.room=h->room,.health=h->health,.speed=h->speed,.animation=h->animation,.frame=h->frame};
  Tr3HomeItem *q=c->enemy>=0?w->items+c->enemy:&lara;int present=q!=&lara || c->hurt || p->object==40;
  int move=q==&lara && h->motion_valid?h->motion_angle:q->yaw;
  int dx=q->x-p->x+((14*q->speed*sine(move))>>14),dz=q->z-p->z+((14*q->speed*sine(move+16384))>>14);
  int yaw=tr3_angle(dz,dx),angle=(int16_t)(yaw-p->yaw),enemy_facing=(int16_t)(yaw-q->yaw-32768),ahead=angle> -16384 && angle<16384;
  int distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz,ax=abs(dx),az=abs(dz),dy=p->y-q->y;
  if(q==&lara && (h->state==71 || h->state==72 || h->state==80 || h->state==81 || h->state==84 || h->state==85))dy-=384;
  int pitch=(int16_t)tr3_angle(ax>az?ax+(az>>1):az+(ax>>1),dy),lara_angle=q==&lara?angle:(int16_t)(tr3_angle(h->z-p->z,h->x-p->x)-p->yaw);
  int eb=creature_box(h->level,q->room,q->x,q->z),zone=tr3_nav_zone(h->level,&c->lot,w->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,w->flipped,eb);
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={q->x,q->y,q->z,q->yaw,eb,q->health,q->hit};
  tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,present?&e:NULL,&c->mood,zone,ez,&w->control_random,c->target,0,q!=&lara || !present,c->alerted,distance,0);
  turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
  if(p->hit || (p->object==40 && (distance<0x100000 || london_lara_visible(h,p,lara_angle,distance)))){if(!c->alerted)world_sound(h,300,p->room,p->x,p->y,p->z,0);for(int i=0;i<5;i++){int n=w->lot_slots[i]-1;if(n>=0 && w->items[w->creatures[n].index].object==p->object && w->items[w->creatures[n].index].status==1)w->creatures[n].alerted=1;}}
  int targetable=mercenary_targetable(h,p,q,ahead,distance,present);
  Tr3Mercenary t={.state=p->state,.goal=p->goal,.flags=c->flags,.max_turn=c->max_turn,.mood=c->mood,.alerted=c->alerted,.ahead=ahead,.distance=distance,.zones_equal=zone==ez,.targetable=targetable,.angle=angle,.pitch=pitch,.lara_angle=lara_angle,.turn=turn,.animation_offset=p->animation-tr3_u16(model+16),.yaw=p->yaw,.random=w->control_random};
  if(p->object==40)tr3_smp_decide(&t,c->ai,c->reached,distance,&c->head);else tr3_mercenary_decide(&t);p->goal=t.goal;p->yaw=t.yaw;c->max_turn=t.max_turn;c->flags=t.flags;w->control_random=t.random;tilt=t.tilt;joints[0]=t.torso_yaw;joints[1]=t.torso_pitch;joints[2]=t.head;
  if(t.shoot){
   Tr3EnemyShot shot={.distance=distance,.speed=q->speed,.angle=enemy_facing,.targetable=targetable,.random=w->control_random};tr3_enemy_shot(&shot);w->control_random=shot.random;mercenary_shot_effects(h,p);
   if(shot.hit){
    if(q==&lara){int at[3],joint=tr3_nav_random(&w->control_random)*25/32767;bullet_lara_point(h,joint,at);creature_blood_point(h,h->room,at,h->yaw);world_sound(h,50,h->room,h->x,h->y,h->z,0);h->health=(int16_t)(h->health-28);h->hit=1;}
    else{q->health=(int16_t)(q->health-2);q->hit=1;int joint=tr3_nav_random(&w->control_random)&15;if(joint>14)joint=0;creature_blood(h,q,joint,0,0,0);}
   }else if(shot.valid && q==&lara){
    /* ShotLara's miss callback 45b7c0: scatter on Lara's cached floor,
       then Ricochet 42e270. Its two random offsets precede spark RNG. */
    int point[3];tr3_enemy_miss(&w->control_random,h->x,tr3_home_floor(h,h->x,h->y,h->z),h->z,point);
    Tr3Spark sparks[2];int angle=((int16_t)-tr3_angle(point[2]-h->z,point[0]-h->x)>>4)&4095;
    winston_ricochet(sparks,&w->control_random,point,angle);for(int k=0;k<2;k++)gun_spark(h,sparks+k);
    world_sound(h,10,h->room,point[0],point[1],point[2],0);
   }
   int from[]={p->x,p->y-768,p->z,p->room},to[]={q->x,q->y-768,q->z,q->room};gun_clip(h,from,to);bullet_smash(h,from,to);
  }
 }
 int delta=(int16_t)(tilt*4-p->roll);p->roll=(int16_t)(p->roll+(delta>546?546:delta< -546?-546:delta));for(int i=0;i<3;i++)coastal_joint_step(p->item_flags+i,joints[i]);
 creature_move(h,c,turn);if(p->status==2){p->health=-16384;p->flags|=0x100;}
}
