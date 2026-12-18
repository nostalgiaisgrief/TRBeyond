#include "tr3_diver.h"
/* GetWaterSurface 423d70 uses raw vertical portals, without floor tilt. */
static int diver_surface(Tr3Home *h,Tr3HomeItem *p){
 int room=p->room;const uint8_t *s=world_sector(h->level,room,p->x,p->z);
 int water=(h->level->rooms[room].flags&1)!=0;
 for(unsigned i=0;s && i<h->level->room_count;i++){
  int next=s[water?6:4];if(next==255 || (unsigned)next>=h->level->room_count)return -32512;
  if(((h->level->rooms[next].flags&1)!=0)!=water)return (int8_t)s[water?7:5]*256;
  room=next;s=world_sector(h->level,room,p->x,p->z);
 }
 return -32512;
}
/* DiverHarpoon 423cf0 and ShootAtLara 4552c0. Shared FX slots are saved. */
static void diver_fire(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;int point[3];creature_point(h,p,18,17,164,44,point);
 int i=tr3_effect_slot_create(&w->effects);if(i<0)return;
 Tr3GunShell *b=w->shells+i;memset(b,0,sizeof *b);w->shell_alive[i]=0;w->effects.object[i]=b->object=306;
 b->x=point[0];b->y=point[1];b->z=point[2];b->room=(int16_t)p->room;b->speed=150;b->shade=3584;
 int dx=h->x-b->x,dz=h->z-b->z,dy=h->y-b->y,top=frame_bound(h,4),bottom=frame_bound(h,6);
 dy+=bottom+((top-bottom)*3)/4;
 b->pitch=(int16_t)-tr3_angle((int)sqrt((double)dx*dx+(double)dz*dz),dy);
 b->yaw=(int16_t)tr3_angle(dz,dx);
 b->pitch+=(tr3_nav_random(&w->control_random)-16384)/64;
 b->yaw+=(tr3_nav_random(&w->control_random)-16384)/64;
}
static void world_diver_bolt(Tr3Home *h,int i){
 HomeWorld *w=h->level->home_world;Tr3GunShell *b=w->shells+i;
 if(!(h->level->rooms[b->room].flags&1) && b->pitch> -12288)b->pitch-=182;
 b->y+=(b->speed*sine(-b->pitch))>>14;int speed=(b->speed*sine(b->pitch+16384))>>14;
 b->z+=(speed*sine(b->yaw+16384))>>14;b->x+=(speed*sine(b->yaw))>>14;
 int room=b->room;Sector s=creature_sector(h,&room,b->x,b->y,b->z);
 /* Original geometry branch plays impact sound without freeing the bolt. */
 if(b->y>=s.floor || b->y<=s.ceiling){world_sound(h,10,b->room,b->x,b->y,b->z,0);return;}
 b->room=(int16_t)room;
 int dx=b->x-h->x,dy=b->y-h->y,dz=b->z-h->z;
 if(abs(dx)<=200 && abs(dz)<=200 && abs(dy)<=3072 && dx*dx+dz*dz<=40000 && dy>=frame_bound(h,4) && dy<=frame_bound(h,6)+100){
  h->health=(int16_t)(h->health-50);h->hit=1;world_sound(h,317,b->room,b->x,b->y,b->z,0);tr3_effect_slot_kill(&w->effects,i);
  b->yaw=h->yaw;b->speed=h->speed;b->bounces=b->frame=0;
 }
 if(h->level->rooms[b->room].flags&1 && h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_DIVER_TRAIL,i,&w->control_random);
}
static void world_diver_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,26);if(!model)return;
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;if(p->status==3)p->status=1;
 if(p->health<=0){
  if(p->state!=9){p->animation=tr3_u16(model+16)+16;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=9;}
  Tr3Home probe=*h;probe.room=p->room;probe.x=p->x;probe.y=p->y;probe.z=p->z;
  p->health=-16384;p->pitch=0;int surface=water_height(&probe);if(p->y>surface)p->y-=32;if(p->y<surface)p->y=surface;
  world_animate(h->level,p);int room=p->room;Sector s=creature_sector(h,&room,p->x,p->y,p->z);p->floor=s.floor;p->room=room;world_link_room(w,p);return;
 }
 p->box=creature_box(h->level,p->room,p->x,p->z);int eb=creature_box(h->level,h->room,h->x,h->z),ez=8192;
 if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
 Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},enemy={h->x,h->y,h->z,h->yaw,eb,h->health,0};
 int move=h->motion_valid?h->motion_angle:h->yaw,dx=creature_ai_delta(h->x-p->x,h->speed,move,p->yaw,50),dz=creature_ai_delta(h->z-p->z,h->speed,move+16384,p->yaw+16384,50);
 int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
 tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,&enemy,&c->mood,8192,ez,&w->control_random,c->target,0,2,c->alerted,distance,0);
 int from[]={p->x,p->y-(h->water?0:256),p->z},to[]={h->x,h->y-(h->water?0:612),h->z};
 int visible=0;
 if(!h->water || (angle> -8192 && angle<8192))visible=gun_los(h,from,to,p->room,h->room);
 if(!h->water && visible){c->target[0]=h->x;c->target[1]=h->y;c->target[2]=h->z;}
 if(angle< -8192 || angle>8192)visible=0;
 int turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn),surface=diver_surface(h,p);
 Tr3Diver d={p->state,p->goal,c->flags,c->max_turn,c->mood,c->target[1],p->y,surface+512,c->lot.fly,visible,0};
 tr3_diver_decide(&d);p->goal=d.goal;c->flags=d.flags;c->max_turn=d.max_turn;if(d.shoot)diver_fire(h,p);
 creature_move(h,c,turn);
 if(p->state==1 || p->state==3 || p->state==4){if(p->y<surface+512){p->y=surface+512;if(p->pitch>364)p->pitch-=364;else if(p->pitch>0)p->pitch=0;}}
 else p->y=surface;
}
