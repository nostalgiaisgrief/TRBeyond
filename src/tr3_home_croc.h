/* Owned CrocodileControl 4234f0, CreatureFloat 416570,
   CreatureUnderwater 416620 and the aquatic CreatureAnimation branch. */
static void world_croc_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,32);if(!model)return;
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;if(p->status==3)p->status=1;
 Tr3Home probe=*h;probe.x=p->x;probe.y=p->y;probe.z=p->z;probe.room=p->room;
 if(p->health<=0){
  if(p->state!=3){p->animation=tr3_u16(model+16)+4;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=3;}
  p->health=-16384;p->pitch=0;int surface=water_height(&probe);if(p->y>surface)p->y-=32;if(p->y<surface)p->y=surface;
  world_animate(h->level,p);int room=p->room;Sector s=creature_sector(h,&room,p->x,p->y,p->z);p->floor=s.floor;p->room=room;world_link_room(w,p);return;
 }
 p->box=creature_box(h->level,p->room,p->x,p->z);int eb=creature_box(h->level,h->room,h->x,h->z),ez=8192;
 if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
 Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},enemy={h->x,h->y,h->z,h->yaw,eb,h->health,0};
 int move=h->motion_valid?h->motion_angle:h->yaw,dx=h->x-p->x+((14*h->speed*sine(move))>>14)-((200*sine(p->yaw))>>14),dz=h->z-p->z+((14*h->speed*sine(move+16384))>>14)-((200*sine(p->yaw+16384))>>14);
 int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384,bite=ahead && h->health>0 && abs(h->y-p->y)<=512;
 int force=!(h->level->rooms[h->room].flags&1) && w->course.vehicle<0?-1:0;
 Tr3HomeItem lara={.animation=h->animation,.frame=h->frame};int top=h->water?0:creature_frame_top(h->level,&lara);
 tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,&enemy,&c->mood,8192,ez,&w->control_random,c->target,force,1,c->alerted,0,top);
 tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],546);
 if(p->state==1){if(bite && p->touch)p->goal=2;}
 else if(p->state==2){
  if(p->frame==tr3_i16(h->level->animations.data+32*p->animation+16))p->required=0;
  if(!bite || !p->touch)p->goal=1;
  else if(!p->required){creature_blood(h,p,9,5,-21,467);h->health=(int16_t)(h->health-100);h->hit=1;p->required=1;}
 }
 int head=ahead?angle:0,delta=(int16_t)(head-c->head);c->head=(int16_t)(c->head+(delta>910?910:delta< -910?-910:delta));if(c->head>12288)c->head=12288;if(c->head< -12288)c->head=-12288;
 int surface=water_height(&probe)+256;if(p->y<surface){p->y=surface;if(p->pitch>364)p->pitch-=364;else if(p->pitch>0)p->pitch=0;}
 creature_move(h,c,0);
}
