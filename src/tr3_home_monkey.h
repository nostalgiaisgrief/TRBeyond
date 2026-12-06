#include "tr3_monkey.h"
static void monkey_blood(Tr3Home *h,const Tr3HomeItem *p);
static HomeCreature *monkey_creature(HomeWorld *w,int index){
 for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index==index)return w->creatures+n;
 return NULL;
}
static int monkey_same_zone(Tr3Home *h,HomeCreature *c,const Tr3HomeItem *q){
 HomeWorld *w=h->level->home_world;Tr3HomeItem *p=w->items+c->index;
 int box=creature_box(h->level,q->room,q->x,q->z);
 return box!=2047 && tr3_nav_zone(h->level,&c->lot,((HomeWorld *)h->level->home_world)->flipped,p->box)==tr3_nav_zone(h->level,&c->lot,((HomeWorld *)h->level->home_world)->flipped,box);
}
/* GetAITarget 416b60. -1 denotes Lara, -2 no target. */
static void monkey_target(Tr3Home *h,HomeCreature *c){
 HomeWorld *w=h->level->home_world;Tr3HomeItem *p=w->items+c->index;int type=-1,marker=0;
 if(c->ai&1){c->enemy=-1;if(!c->alerted)return;c->ai&=~1;if(c->ai&2)c->ai|=8;if(p->object!=71)return;}
 if(c->ai&4){if(c->alerted || c->hurt){c->ai&=~4;if(c->ai&2)c->ai|=8;return;}type=c->patrol?79:76;marker=1;}
 else if(c->ai&2){if(!(c->ai&8) && !c->hurt){c->enemy=-1;return;}type=75;marker=1;}
 else if(c->ai&16){if(c->hurt){c->enemy=-1;c->alerted=1;c->ai&=~16;return;}if(p->hit){c->ai&=~16;return;}type=78;marker=1;}
 else if(p->object==71 && c->carried<0)type=c->ai==8?227:176;
 if(type<0)return;
 if(c->enemy>=0 && w->items[c->enemy].object==type){
  Tr3HomeItem *q=w->items+c->enemy;
  if(marker && (type!=75 || p->object!=71) && abs(q->x-p->x)<768 && abs(q->y-p->y)<768 && abs(q->z-p->z)<768){
   if(type==78){c->reached=1;c->ai&=~16;}else{
    Tr3Home trigger=*h;trigger.x=q->x;trigger.y=q->y;trigger.z=q->z;trigger.room=q->room;
    int room=q->room;creature_sector(h,&room,q->x,q->y,q->z);q->room=room;world_triggers_kind(&trigger,room,1);
    if(type==75){c->reached=1;c->enemy=-1;c->ai=(c->ai&~10)|1;c->alerted=0;}else c->patrol=!c->patrol;
   }
  }
  return;
 }
 for(unsigned i=0;i<w->count;i++){
  Tr3HomeItem *q=w->items+i;
  if(q->object!=type || q->room==255 || (!marker && (q->status==3 || w->item_ai[i] || (q->flags&0x8000))) || (marker && (type!=75 || p->object!=71) && q->yaw!=p->item_flags[3]))continue;
  if(monkey_same_zone(h,c,q)){c->enemy=(int)i;return;}
 }
}
static void monkey_drop(Tr3Home *h,HomeCreature *c){
 HomeWorld *w=h->level->home_world;Tr3HomeItem *p=w->items+c->index;
 if(c->carried>=0){Tr3HomeItem *q=w->items+c->carried;q->x=p->x;q->y=p->y;q->z=p->z;q->room=p->room;q->status=0;w->item_ai[c->carried]=1;world_link_room(w,q);c->carried=-1;}
}
/* CreatureVault 416713..41683c, after CreatureAnimation has moved the item. */
static int monkey_vault_finish(HomeWorld *w,Tr3HomeItem *p,int x,int z,int y,int room){
 int result=p->floor>y+896?-4:p->floor>y+640?-3:p->floor>y+384?-2:p->y>y-384?0:p->y>y-640?2:p->y>y-896?3:4;
 if(!result)return 0;
 int nx=p->x>>10,nz=p->z>>10;
 if(z==nz){if(x==nx)return 0;if(x<nx){p->yaw=16384;p->x=(nx<<10)-128;}else{p->yaw=-16384;p->x=(x<<10)+128;}}
 else if(x==nx){if(z<nz){p->yaw=0;p->z=(nz<<10)-128;}else{p->yaw=-32768;p->z=(z<<10)+128;}}
 p->floor=p->y=y;p->room=room;world_link_room(w,p);return result;
}
static int monkey_vault(Tr3Home *h,HomeCreature *c,int turn){
 HomeWorld *w=h->level->home_world;Tr3HomeItem *p=w->items+c->index;
 int x=p->x>>10,z=p->z>>10,y=p->y,room=p->room;
 creature_move(h,c,turn);return monkey_vault_finish(w,p,x,z,y,room);
}
static void world_monkey_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,71);if(!model)return;int base=tr3_u16(model+16);
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;
 if(p->status==3)p->status=1;
 int turn=0,head=0,tilt=0;
 if(p->health<=0){if(p->state!=11){p->animation=base+14;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=11;}}
 else{
  p->box=creature_box(h->level,p->room,p->x,p->z);
  if(p->hit){c->hurt=c->alerted=1;creature_alert_same_type(w,p->object);}
  monkey_target(h,c);if(c->hurt)c->enemy=-1;
  /* CreatureAIInfo supplies Lara when GetAITarget did not find a pickup. */
  if(c->enemy==-2)c->enemy=-1;
  Tr3HomeItem lara={.object=0,.x=h->x,.y=h->y,.z=h->z,.yaw=h->yaw,.room=h->room,.health=h->health,.speed=h->speed};
  Tr3HomeItem *q=c->enemy>=0?w->items+c->enemy:&lara;
  int move=q==&lara && h->motion_valid?h->motion_angle:q->yaw;
  int dx=q->x-p->x+((14*q->speed*sine(move))>>14);
  int dz=q->z-p->z+((14*q->speed*sine(move+16384))>>14);
  int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384;
  int distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
  int ex=creature_box(h->level,q->room,q->x,q->z),zone=tr3_nav_zone(h->level,&c->lot,((HomeWorld *)h->level->home_world)->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,((HomeWorld *)h->level->home_world)->flipped,ex);
  if((unsigned)ex<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*ex+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={q->x,q->y,q->z,q->yaw,ex,q==&lara?q->health:1,q->hit};
  int suppress=q==&lara && !c->hurt && tr3_model(h->level,28);
  if(suppress)c->enemy=-2;
  tr3_winston_mood(h->level,&c->lot,c->nodes,w->flipped,&a,suppress?NULL:&e,&c->mood,zone,ez,&w->control_random,c->target);
  turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
  int lx=h->x-p->x,lz=h->z-p->z;
  Tr3Monkey d={.state=p->state,.goal=p->goal,.required=p->required,.max_turn=c->max_turn,.flags=c->flags,.yaw=p->yaw,.ai=c->ai,.mood=c->mood,.reached=c->reached,.targeted=w->pistols.target==index,.distance=distance,.lara_distance=q==&lara?distance:abs(lx)>32000 || abs(lz)>32000?INT32_MAX:lx*lx+lz*lz,.ahead=ahead,.bite=ahead && q->health>0 && abs(q->y-p->y)<=512,.angle=angle,.enemy_object=q->object,.enemy_above=h->y<p->y,.enemy_near=abs(q->y-p->y)<256,.enemy_present=!suppress,.touch=p->touch,.random=w->control_random};
  if(p->state>=12 && p->state<=14)d.enemy_near=!suppress && abs(q->x-p->x)<256 && abs(q->z-p->z)<256 && abs(q->y-p->y)<=256;
  tr3_monkey_decide(&d);w->control_random=d.random;p->goal=d.goal;p->yaw=d.yaw;c->flags=d.flags;c->max_turn=d.max_turn;head=d.head;if(p->state==4)tilt=turn/2;
  if(d.damage){if(q==&lara){h->health=(int16_t)(h->health-d.damage);h->hit=1;}else{q->health=(int16_t)(q->health-d.damage);q->hit=1;}monkey_blood(h,p);}
  if(p->state==5){
   c->reached=1;
   if(c->enemy>=0){
    int frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16);
    if((q->object==176 || q->object==227) && frame==12){
     if(q->room!=255 && q->status!=3 && !(q->flags&0x8000)){c->carried=c->enemy;q->room=255;world_link_room(w,q);for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].enemy==c->enemy && w->creatures+n!=c)w->creatures[n].enemy=-2;if(c->ai!=8)c->ai|=10;}
     c->enemy=-2;
    }else if(q->object==75 && frame==12){monkey_drop(h,c);c->ai=0;c->enemy=-2;}
    else{c->max_turn=0;p->yaw=(int16_t)(p->yaw+(angle>1274?1274:angle< -1274?-1274:angle));}
   }
  }
 }
 int delta=(int16_t)(tilt*4-p->roll);p->roll=(int16_t)(p->roll+(delta>546?546:delta< -546?-546:delta));
 delta=(int16_t)(head-c->head);c->head=(int16_t)(c->head+(delta>910?910:delta< -910?-910:delta));if(c->head>12288)c->head=12288;if(c->head< -12288)c->head=-12288;
 if(p->state<15){int vault=monkey_vault(h,c,turn),offset=0,state=0;
  switch(vault){case -4:offset=20;state=18;break;case -3:offset=21;state=19;break;case -2:offset=22;state=20;break;case 2:offset=19;state=17;break;case 3:offset=18;state=16;break;case 4:offset=17;state=15;break;}
  if(state){c->max_turn=0;p->animation=base+offset;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=state;}
 }else{c->max_turn=0;creature_move(h,c,turn);}
 if(p->status==2){
  p->health=-16384;p->flags|=0x100;
  if(c->carried>=0){Tr3HomeItem *q=w->items+c->carried;q->x=(p->x&~511)|512;q->z=(p->z&~511)|512;q->room=p->room;int room=q->room;q->y=creature_sector(h,&room,q->x,p->y,q->z).floor;q->status=0;world_link_room(w,q);}
 }
}
int tr3_home_monkey_pose(const Tr3Home *h,unsigned index,int out[3]){
 HomeWorld *w=h->level->home_world;if(!w || index>=w->count)return 0;HomeCreature *c=monkey_creature(w,(int)index);if(!c)return 0;
 out[0]=c->head;out[1]=c->ai==8?124:123;out[2]=w->items[index].health<=0?-1:c->ai==8?(c->carried>=0?(int)0xffff6e6fu:(int)0xffff6f6fu):c->carried>=0?(int)0xfffffeffu:-1;return 1;
}
