#include "tr3_blowpipe.h"
static void world_dart_smoke(Tr3Home *h,int x,int y,int z,int vx,int vz,int hit);
static void coastal_joint_step(int *value,int goal){int d=(int16_t)(goal-*value);*value=(int16_t)(*value+(d>910?910:d< -910?-910:d));if(*value>12288)*value=12288;if(*value< -12288)*value=-12288;}
/* BlowpipeControl 411710: the authored SHORE actors all target Lara. */
static void world_blowpipe_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,21);if(!model)return;
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;if(p->status==3)p->status=1;
 int turn=0,tilt=0,joints[4]={0};
 if(p->health<=0){if(p->state!=9){p->animation=tr3_u16(model+16)+((p->state==1 || p->state==4)?21:20);p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=9;}}
 else{
  p->box=creature_box(h->level,p->room,p->x,p->z);int eb=creature_box(h->level,h->room,h->x,h->z);
  int zone=tr3_nav_zone(h->level,&c->lot,w->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,w->flipped,eb);
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},enemy={h->x,h->y,h->z,h->yaw,eb,h->health,0};
  int move=h->motion_valid?h->motion_angle:h->yaw,dx=h->x-p->x+((14*h->speed*sine(move))>>14),dz=h->z-p->z+((14*h->speed*sine(move+16384))>>14);
  int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384,distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
  tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,&enemy,&c->mood,zone,ez,&w->control_random,c->target,p->hit && h->poison>=256?2:0,2,c->alerted,distance,0);
  turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->mood?c->max_turn:364);
  const uint8_t *b=world_item_frame(h->level,p);Tr3HomeItem lara=creature_lara_item(h);const uint8_t *lb=world_item_frame(h->level,&lara);
  int from[]={p->x,p->y+((3*tr3_i16(b+4)+tr3_i16(b+6))>>2),p->z},to[]={h->x,h->y+((3*tr3_i16(lb+4)+tr3_i16(lb+6))>>2),h->z};
  int can_shoot=h->health>0 && ahead && distance<0x4000000 && gun_los(h,from,to,p->room,h->room);
  int visible_angle=(int16_t)(angle-p->item_flags[2]),visible_from[]={p->x,p->y-768,p->z};
  int visible=h->health>0 && visible_angle> -16384 && visible_angle<16384 && distance<0x4000000 && gun_los(h,visible_from,to,p->room,h->room);
  if(p->hit || ((distance<1024 || visible) && abs(h->y-p->y)<2048)){
   /* AlertAllGuards 4169c0 only visits occupied LOT slots of the same type. */
   for(int i=0;i<5;i++){int slot=w->lot_slots[i]-1;if(slot>=0){HomeCreature *other=w->creatures+slot;Tr3HomeItem *q=w->items+other->index;if(q->object==21 && q->status==1)other->alerted=1;}}
  }
  int ax=abs(dx),az=abs(dz),dy=p->y-h->y;
  if(h->state==71 || h->state==72 || h->state==80 || h->state==81 || h->state==84 || h->state==85)dy-=384;
  int angles[2]={angle,(int16_t)tr3_angle(ax>az?ax+(az>>1):az+(ax>>1),dy)};if(ahead){joints[0]=angle>>1;joints[2]=angle>>1;}
  if(ahead && (p->state==1 || p->state==4)){joints[0]=angle;joints[1]=p->state==1?angles[1]>>1:angles[1];joints[2]=(angle>>1)-joints[0];}
  Tr3Blowpipe t={.state=p->state,.goal=p->goal,.max_turn=c->max_turn,.flags=c->flags,.mood=c->mood,.targeted=w->pistols.target==index,.ahead=ahead,.bite=ahead && h->health>0 && abs(h->y-p->y)<=512,.distance=distance,.hit=p->hit,.touch=p->touch,.frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16),.angle=angle,.can_shoot=can_shoot,.turn=turn,.random=w->control_random};
  tr3_blowpipe_decide(&t);p->goal=t.goal;c->max_turn=t.max_turn;c->flags=t.flags;w->control_random=t.random;tilt=t.tilt;p->yaw=(int16_t)(p->yaw+t.yaw_adjust);
  if(t.damage){h->health=(int16_t)(h->health-t.damage);h->hit=1;world_sound(h,70,p->room,p->x,p->y,p->z,0);creature_blood(h,p,13,0,0,-200);}
  if(t.fire){
   unsigned n=h->level->items.count;while(n<w->count && w->items[n].status!=3)n++;
   if(n<world_capacity(h->level)){
    if(n==w->count)w->count++;Tr3HomeItem *q=w->items+n;memset(q,0,sizeof *q);q->object=90;q->room=p->room;q->other_room=q->linked_room=-1;
    int point[3],far[3];creature_point(h,p,13,8,40,-248,point);creature_point(h,p,13,8,40,-496,far);gun_angles(far[0]-point[0],far[1]-point[1],far[2]-point[2],angles);
    q->x=point[0];q->y=point[1];q->z=point[2];q->yaw=angles[0];q->pitch=angles[1];q->speed=256;
    const uint8_t *m=tr3_model(h->level,90);q->animation=m?tr3_u16(m+16):0;const uint8_t *a=h->level->animations.data+q->animation*32;q->frame=tr3_i16(a+16);q->state=q->goal=tr3_i16(a+6);world_activate(w,q);world_link_room(w,q);
    creature_point(h,p,13,8,40,-152,point);for(int i=0;i<2;i++)world_dart_smoke(h,point[0],point[1],point[2],0,0,1);
   }
  }
 }
 int delta=(int16_t)(tilt*4-p->roll);p->roll=(int16_t)(p->roll+(delta>546?546:delta< -546?-546:delta));for(int i=0;i<4;i++)coastal_joint_step(p->item_flags+i,joints[i]);
 creature_move(h,c,turn);if(p->status==2){p->health=-16384;p->flags|=0x100;}
}
