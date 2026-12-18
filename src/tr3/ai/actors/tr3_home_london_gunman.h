#include "tr3_london_gunman.h"
/* TargetVisible 45b540 uses head-relative sight and a fixed eye height. */
static int london_lara_visible(Tr3Home *h,Tr3HomeItem *p,int angle,int distance){
 int relative=(int16_t)(angle-p->item_flags[2]);if(h->health<=0 || relative<=-16384 || relative>=16384 || distance>=0x4000000)return 0;
 Tr3HomeItem lara=creature_lara_item(h);const uint8_t *b=world_item_frame(h->level,&lara);
 int from[]={p->x,p->y-768,p->z,p->room},to[]={h->x,h->y+((3*tr3_i16(b+4)+tr3_i16(b+6))>>2),h->z,h->room};return gun_clip(h,from,to);
}
/* 46a0a2: hazardous navigation box, with the draw-stream blood variant 42e460. */
static void london_box_damage(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;if((unsigned)p->box>=h->level->boxes.count || !(tr3_u16(h->level->boxes.data+8*p->box+6)&0x4000))return;
 int yaw=(int16_t)(tr3_nav_random(&w->control_random)*2);tr3_nav_random(&w->control_random);int y=p->y-(tr3_nav_random(&w->control_random)&255)-32;
 for(int n=0;n<3;n++){
  int point[3];point[2]=p->z+256-((tr3_nav_random(&w->draw_random)*512)>>15);point[1]=y;point[0]=p->x+256-((tr3_nav_random(&w->draw_random)*512)>>15);
  if(h->level->rooms[p->room].flags&1){Tr3Home at=*h;at.x=point[0];at.y=point[1];at.z=point[2];at.room=p->room;if(h->water_sink)h->water_sink(h->sound_user,&at,2,&w->draw_random);}
  else{Tr3Spark sparks[13];int count=(tr3_nav_random(&w->draw_random)&7)+6;winston_blood_count(sparks,&w->draw_random,point,yaw,count,0);for(int i=0;i<count;i++)gun_spark(h,sparks+i);}
 }
 p->health=(int16_t)(p->health-20);
}
static void world_london_gunman_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,p->object);if(!model)return;
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;if(p->status==3)p->status=1;
 int turn=0,tilt=0,joints[3]={0};
 if(p->age){int light[7];creature_point(h,p,7,0,300,64,light);light[3]=p->age*2+8;light[4]=24;light[5]=16;light[6]=4;if(h->light_sink)h->light_sink(h->sound_user,light);}
 london_box_damage(h,p);
 if(p->health<=0){
  if(p->state!=7){p->animation=tr3_u16(model+16)+19;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=7;c->flags=!(tr3_nav_random(&w->control_random)&1);}
  else if(c->flags){
   int frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16);
   if(frame>44 && frame<52 && !(p->frame&3)){
    Tr3HomeItem lara=creature_lara_item(h);lara.health=h->health;lara.speed=h->speed;int dx=h->x-p->x,dz=h->z-p->z,angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
    if(angle> -8192 && angle<8192 && mercenary_targetable(h,p,&lara,1,distance,1)){
     joints[0]=joints[2]=angle;Tr3EnemyShot shot={.distance=distance,.speed=h->speed,.angle=(int16_t)(tr3_angle(dz,dx)-h->yaw-32768),.targetable=1,.random=w->control_random};tr3_enemy_shot(&shot);w->control_random=shot.random;mercenary_shot_effects(h,p);
     if(shot.hit){int point[3];bullet_lara_point(h,tr3_nav_random(&w->control_random)*25/32767,point);creature_blood_point(h,h->room,point,h->yaw);world_sound(h,50,h->room,h->x,h->y,h->z,0);h->health=(int16_t)(h->health-84);h->hit=1;}
     else if(shot.valid){int point[3];tr3_enemy_miss(&w->control_random,h->x,tr3_home_floor(h,h->x,h->y,h->z),h->z,point);Tr3Spark sparks[2];winston_ricochet(sparks,&w->control_random,point,((int16_t)-tr3_angle(point[2]-h->z,point[0]-h->x)>>4)&4095);for(int k=0;k<2;k++)gun_spark(h,sparks+k);world_sound(h,10,h->room,point[0],point[1],point[2],0);}
     int from[]={p->x,p->y-768,p->z,p->room},to[]={h->x,h->y-768,h->z,h->room};gun_clip(h,from,to);bullet_smash(h,from,to);world_sound(h,p->object==63?137:72,p->room,p->x,p->y,p->z,0x6000);
    }
   }
  }
 }else{
  p->box=creature_box(h->level,p->room,p->x,p->z);
  if(c->ai)monkey_target(h,c);else c->enemy=-1;
  Tr3HomeItem lara={.object=0,.x=h->x,.y=h->y,.z=h->z,.yaw=h->yaw,.room=h->room,.health=h->health,.speed=h->speed,.animation=h->animation,.frame=h->frame};
  Tr3HomeItem *q=c->enemy>=0?w->items+c->enemy:&lara;int present=1;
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
  int adx=h->x-p->x,adz=h->z-p->z,alert_distance=q==&lara?distance:(int32_t)((uint32_t)adx*adx+(uint32_t)adz*adz);
  if(p->hit || ((alert_distance<0x100000 || london_lara_visible(h,p,lara_angle,alert_distance)) && abs(h->y-p->y)<2048)){if(!c->alerted)world_sound(h,p->object==63?300:299,p->room,p->x,p->y,p->z,0);creature_alert_same_type(w,p->object);}
  int targetable=mercenary_targetable(h,p,q,ahead,distance,present);
  Tr3Mercenary t={.state=p->state,.goal=p->goal,.flags=c->flags,.max_turn=c->max_turn,.mood=c->mood,.alerted=c->alerted,.ahead=ahead,.distance=distance,.zones_equal=zone==ez,.targetable=targetable,.angle=angle,.pitch=pitch,.lara_angle=lara_angle,.turn=turn,.animation_offset=p->animation-tr3_u16(model+16),.yaw=p->yaw,.random=w->control_random};
  int ldx=h->x-p->x,ldz=h->z-p->z,ld=abs(ldx)>32000 || abs(ldz)>32000?INT32_MAX:ldx*ldx+ldz*ldz;tr3_london_gunman_ai(&t,c->ai,c->reached,ld,&c->head);p->goal=t.goal;p->yaw=t.yaw;c->max_turn=t.max_turn;c->flags=t.flags;w->control_random=t.random;tilt=t.tilt;joints[0]=t.torso_yaw;joints[1]=t.torso_pitch;joints[2]=t.head;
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
 creature_move(h,c,turn);if(p->status==2){p->health=-16384;p->flags|=0x100;if(c->carried>=0)monkey_drop(h,c);}
}

