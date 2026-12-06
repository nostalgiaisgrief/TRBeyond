#include "tr3_compound_gunman.h"
static void world_compound_gunman_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,61);if(!model)return;
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;if(p->status==3)p->status=1;
 int turn=0,tilt=0,joints[3]={0};
 if(p->age){int light[7];creature_point(h,p,13,0,160,40,light);light[3]=p->age*2+4;light[4]=24;light[5]=16;light[6]=4;if(h->light_sink)h->light_sink(h->sound_user,light);}
 if(p->health<=0){
  p->health=0;
  if(p->state!=13){p->animation=tr3_u16(model+16)+14;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=13;}
  else if(!(tr3_nav_random(&w->control_random)&3)){
   int frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16);
   if(frame==1){
    Tr3HomeItem lara=creature_lara_item(h);lara.health=h->health;lara.speed=h->speed;
    int dx=h->x-p->x,dz=h->z-p->z,angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
    if(angle> -8192 && angle<8192 && mercenary_targetable(h,p,&lara,1,distance,1)){
     joints[0]=joints[2]=angle;LondonGuardShot ctx={h,p,&lara,distance,(int16_t)(tr3_angle(dz,dx)-h->yaw-32768),1,32};london_guard_shot(&ctx,&w->control_random);world_sound(h,72,p->room,p->x,p->y,p->z,0x6000);
    }
   }
  }
 }else{
  p->box=creature_box(h->level,p->room,p->x,p->z);
  if(c->ai)monkey_target(h,c);else{c->enemy=-1;int lx=h->x-p->x,lz=h->z-p->z,ld=(int32_t)((uint32_t)lx*lx+(uint32_t)lz*lz);
   /* Original compares each slot against Lara, retaining the last qualifying one. */
   for(int n=0;n<5;n++){int slot=w->lot_slots[n]-1;if(slot<0)continue;int other=w->creatures[slot].index;if(other<0 || other==index)continue;Tr3HomeItem *candidate=w->items+other;if(candidate->object!=62)continue;int dx=candidate->x-p->x,dz=candidate->z-p->z;int distance=(int32_t)((uint32_t)dx*dx+(uint32_t)dz*dz);if(distance<ld)c->enemy=other;}}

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
  if(p->hit || alert_distance<0x100000 || london_lara_visible(h,p,lara_angle,alert_distance)){if(!c->alerted)world_sound(h,300,p->room,p->x,p->y,p->z,0);creature_alert_same_type(w,p->object);}
  int targetable=mercenary_targetable(h,p,q,ahead,distance,present);
  int ldx=h->x-p->x,ldz=h->z-p->z,ld=abs(ldx)>32000 || abs(ldz)>32000?INT32_MAX:ldx*ldx+ldz*ldz;
  int room=p->room,look=(int16_t)(p->yaw+lara_angle);Sector cover=creature_sector(h,&room,p->x+((1024*sine(look))>>14),p->y,p->z+((1024*sine(look+16384))>>14));
  Tr3LondonGuard g={.v={.state=p->state,.goal=p->goal,.max_turn=c->max_turn,.mood=c->mood,.ahead=ahead,.distance=distance,.zones_equal=zone==ez,.targetable=targetable,.angle=angle,.pitch=pitch,.lara_angle=lara_angle,.turn=turn,.animation_offset=p->animation-tr3_u16(model+16),.yaw=p->yaw,.random=w->control_random},
   .required=p->required,.frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16),.crouch=p->y>cover.floor+384 && p->y<cover.floor+1152 && ld>0x100000,.hit=p->hit,.targeted=w->pistols.target==index,.ai=c->ai,.reached=c->reached,.lara_distance=ld,.guard=c->head};
  LondonGuardShot ctx={h,p,q,distance,enemy_facing,targetable,32};tr3_compound_gunman_decide(&g,london_guard_shot,&ctx);
  p->goal=g.v.goal;p->required=g.required;p->yaw=g.v.yaw;c->max_turn=g.v.max_turn;c->head=g.guard;w->control_random=g.v.random;tilt=g.v.tilt;joints[0]=g.v.torso_yaw;joints[1]=g.v.torso_pitch;joints[2]=g.v.head;
 }
 int delta=(int16_t)(tilt*4-p->roll);p->roll=(int16_t)(p->roll+(delta>546?546:delta< -546?-546:delta));for(int i=0;i<3;i++)coastal_joint_step(p->item_flags+i,joints[i]);
 creature_move(h,c,turn);if(p->status==2){p->health=-16384;p->flags|=0x100;monkey_drop(h,c);}
}

