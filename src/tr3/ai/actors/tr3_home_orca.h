static void area51_orca_decide(Tr3HomeItem *p,HomeCreature *c,int ahead,int distance,int angle,int zones_equal,int frame,uint32_t *seed){
 if(p->state==7){c->max_turn=0;if(frame==59){p->yaw=(int16_t)(p->yaw+32768);p->pitch=(int16_t)-p->pitch;}}
 else if(p->state==0 || p->state==1){c->flags=0;c->max_turn=364;
  if(c->mood==0)p->goal=(tr3_nav_random(seed)&255)?0:2;
  else if(p->state==1){if(c->mood!=2){if(ahead && distance<0x240000 && zones_equal)p->goal=0;else if(distance>0x240000){if(!(tr3_nav_random(seed)&127))p->goal=2;else if(!ahead)p->goal=0;}}}
  else if(ahead && distance<0x90000)p->goal=4;
  else if(c->mood==2)p->goal=1;
  else if(distance>0x240000){if(angle>=20480 || angle<=-20480)p->goal=7;else p->goal=(tr3_nav_random(seed)&63)?1:6;}
 }
}
/* OrcaControl 45b260: invulnerable, with no contact attack in this controller. */
static void world_orca_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c || (!c->enabled && !creature_enable_jungle(h,c,0)))return;Tr3HomeItem *p=w->items+index;p->health=-16384;if(p->status==3)p->status=1;
 Tr3Home probe=*h;probe.x=p->x;probe.y=p->y;probe.z=p->z;probe.room=p->room;
 p->box=creature_box(h->level,p->room,p->x,p->z);int eb=creature_box(h->level,h->room,h->x,h->z),ez=8192;
 if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
 Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},enemy={h->x,h->y,h->z,h->yaw,eb,h->health,0};
 int move=h->motion_valid?h->motion_angle:h->yaw,dx=creature_ai_delta(h->x-p->x,h->speed,move,p->yaw,200),dz=creature_ai_delta(h->z-p->z,h->speed,move+16384,p->yaw+16384,200);
 int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384;
 int force=!(h->level->rooms[h->room].flags&1) && w->course.vehicle<0?-1:0;
 Tr3HomeItem lara={.animation=h->animation,.frame=h->frame};int top=h->water?0:creature_frame_top(h->level,&lara);
 tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,&enemy,&c->mood,8192,ez,&w->control_random,c->target,force,1,c->alerted,0,top);
 int turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);

 int distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
 area51_orca_decide(p,c,ahead,distance,angle,ez==8192,p->frame-tr3_i16(h->level->animations.data+32*p->animation+16),&w->control_random);
 creature_move(h,c,turn);probe.x=p->x;probe.y=p->y;probe.z=p->z;probe.room=p->room;int surface=water_height(&probe)+204;if(p->y<surface){p->y=surface;if(p->pitch>364)p->pitch-=364;else if(p->pitch>0)p->pitch=0;}
 if(w->tony.phase&4){int point[3];creature_point(h,p,5,-32,16,-300,point);probe.x=point[0];probe.y=point[1];probe.z=point[2];int height=water_height(&probe);if(height!=-32512 && point[1]<height){probe.y=height;int size=-2-(tr3_nav_random(&w->control_random)&1);if(h->frame_sink)h->frame_sink(h->sound_user,&probe,TR3_FRAME_KAYAK_PADDLE,size,&w->control_random);}}
}
