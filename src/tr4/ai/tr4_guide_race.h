/* Von Croy outside script level 1, root 41af00. The race uses a distinct
   controller, not the Angkor tutorial's speech-driven state machine. */
uint32_t tr4g_race_clock(uint32_t ticks,int paused,int cinematic){return ticks&&!paused&&!cinematic?ticks+1:ticks;} /* 449af4..449b22 */
void tr4g_race_guide_tick(Tr4GWorld *w,Tr4GItem *item,Tr4GPlayer *lara){
 Tr4GGuide *g=&item->guide;Tr4GNav *n=&g->nav;Tr4GPlayer *p=&item->pose;
 if(!item->active||!n->nodes||(item->flags&0x8000))return;
 int base=0;for(uint32_t j=0;j<w->nitems;j++)if(w->seeds[j].object==39){base=w->seeds[j].animation;break;}
 int sx=mul_shift(tr4g_sin(w,p->yaw),808,14),sz=mul_shift(tr4g_cos(w,p->yaw),808,14),floors[3];
 for(int j=0;j<3;j++)floors[j]=tr4g_query(w,p->room,p->x+sx*(j+1),p->y,p->z+sz*(j+1)).floor;
 int short_jump=p->y<floors[0]-384&&p->y<floors[1]+256&&p->y>floors[1]-256;
 int long_jump=p->y<floors[0]-384&&p->y<floors[1]-384&&p->y<floors[2]+256&&p->y>floors[2]-256;
 /* GetAITarget's FOLLOW branch, 4429ae. */
 if(g->ai_bits&16){
  if(g->flags&16){g->has_marker=0;g->flags|=1;g->ai_bits&=~16;}
  else if(item->hit)g->ai_bits&=~16;
  else if(!g->has_marker||g->marker.object!=402)tr4g_guide_ai_marker(w,item,402,w->flip_status);
  else if(abs(g->marker.x-p->x)<640&&abs(g->marker.y-p->y)<640&&abs(g->marker.z-p->z)<640){g->flags|=8;g->ai_bits&=~16;}
 }
 Tr4GAiMarker *m=&g->marker;Tr4GPlayer target=*lara;
 if(g->has_marker){target=(Tr4GPlayer){.x=m->x,.y=m->y,.z=m->z,.yaw=m->yaw,.room=m->room};}
 int savedx=p->x,savedz=p->z,savedroom=p->room;
 if(p->animation==base+36||p->animation==base+52){p->x+=sx;p->z+=sz;Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);p->room=(int16_t)q.room;if(p->frame==w->animations[p->animation].base+1)guide_zone_list(w,item,guide_box(w,p->room,p->x,p->z));}
 Tr4GAiInfo info=tr4g_guide_ai(w,item,&target,!g->has_marker,w->flip_status);p->x=savedx;p->z=savedz;p->room=(int16_t)savedroom;guide_mood(w,item,&target,info,w->flip_status);
 int lara_angle=info.angle,lara_distance=info.distance,lara_ahead=0;
 if(g->has_marker){int dx=lara->x-p->x,dz=lara->z-p->z;lara_angle=(int16_t)(-target_angle(w,dz,dx)-p->yaw);lara_ahead=lara_angle> -16384&&lara_angle<16384;lara_distance=(int32_t)((uint32_t)dx*dx+(uint32_t)dz*dz);}
 int turn=tr4g_creature_turn(w,item,g->max_turn),seq=g->sequence,progress=(int8_t)w->tutorial.progress;
 int head=0,torso=0,pitch=0,tilt=0,advance=0,heavy=0,frame=p->frame-w->animations[p->animation].base,flags=g->has_marker?m->flags:0;
 switch(p->state){
 case 1:
  n->flags&=~24;g->attack=0;g->max_turn=0;head=info.angle>>1;if(info.ahead){torso=head;pitch=info.xangle>>1;}
  if(progress<seq||w->tutorial.active_track==80){p->goal=1;break;}
  if(g->flags&8){
   if((!g->has_marker||!flags||(lara_distance>=0x900000&&w->guide_wait_for_lara))&&progress<=seq){advance=1;break;}
   if(g->local!=6)g->local=0;
   switch(flags){
   case 0:case 32:heavy=1;break;
   case 2:guide_animation(w,p,base,37,29);guide_pose_at_marker(p,m);advance=1;break;
   case 4:guide_animation(w,p,base,36,26);n->flags|=8;guide_pose_at_marker(p,m);advance=1;break;
   case 6:if(progress>seq)advance=1;else p->goal=(int16_t)((g->mesh_swap&0x40080)?6:31);break;
   case 8:case 10:if(progress>seq)advance=1;else p->goal=(int16_t)(flags==8?20:7);break;
   case 34:if(progress>seq)advance=2;else p->goal=32;break;
   case 36:if(progress>seq)advance=1;else p->goal=11;break;
   case 40:if(g->local!=6){p->goal=34;guide_pose_at_marker(p,m);}else p->goal=3;break;
   }break;
  }
  if(short_jump||long_jump){g->max_turn=0;guide_animation(w,p,base,22,15);p->goal=(int16_t)(long_jump?16:15);n->flags|=8;}
  else if(g->flags&0x80){Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);p->goal=(int16_t)(q.ceiling==q.floor-1536?4:2);}
  else if(g->has_marker||info.distance>0x64000)p->goal=2;
  break;
 case 2:
  n->flags&=~24;g->max_turn=1092;if(lara_ahead)head=lara_angle;else if(info.ahead)head=info.angle;if(!w->race_timer)w->race_timer=1;
  if(progress<seq)p->goal=1;
  else if(short_jump||long_jump){g->max_turn=0;p->goal=1;}
  else if(g->flags&0x80)p->goal=1;
  else if(g->flags&8){if(flags==32)heavy=1;else p->goal=1;}
  else if(info.distance<0x64000&&flags!=32)p->goal=1;
  else if(info.distance>0x900000)p->goal=3;
  break;
 case 3:
  if(info.ahead)head=info.angle;if(!frame){n->flags&=~8;g->max_turn=1456;}tilt=turn>>1;
  if(g->local==6){g->max_turn=0;p->goal=16;}
  else if(progress<seq||short_jump)p->goal=1;
  else if(long_jump){g->max_turn=0;p->goal=16;}
  else if(g->flags&0x80)p->goal=1;
  else if(g->flags&8){if(flags==32)heavy=1;else if(info.distance>=0x4000)p->goal=1;else if(flags==40){g->max_turn=0;p->yaw=m->yaw;p->goal=16;g->local=6;}}
  else if(info.distance<0x64000&&flags!=32&&flags!=40)p->goal=1;break;
 case 4:{g->max_turn=0;if(info.box!=n->target&&(g->flags&0x80))p->goal=5;else {Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);if(q.ceiling==q.floor-1536)p->goal=1;}break;}
 case 5:{n->flags|=24;g->max_turn=1092;if(info.box==n->target||!(g->flags&0x80)){Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);if(q.ceiling==q.floor-1536)p->goal=4;}break;}
 case 6:if(frame==28){if(g->mesh_swap&0x40080)g->mesh_swap&=~0x40080u;else g->mesh_swap|=0x40080;}break;
 case 15:if(p->animation==base+23)p->goal=3;break;
 case 16:if(p->animation==base+25||frame>7)n->flags|=8;else if(short_jump)p->goal=15;else if(!w->guide_wait_for_lara)p->goal=3;if(g->local==6)p->goal=33;break;
 case 20:if(!frame)guide_pose_at_marker(p,m);else if(frame==120)heavy=1;break;
 case 22:case 35:g->max_turn=0;p->yaw=(int16_t)(p->yaw+clamp(g->local?(int16_t)(m->yaw-p->yaw):lara_angle,-512,512));break;
 case 31:
  if(info.ahead){head=torso=info.angle>>1;pitch=info.xangle>>1;}g->max_turn=0;p->yaw=(int16_t)(p->yaw+clamp(info.angle,-1092,1092));
  if(g->has_marker&&flags==6&&frame>21)heavy=1;
  else if(!g->has_marker&&!g->attack&&frame>15&&frame<26&&abs(target.x-p->x)<512&&abs(target.y-p->y)<=512&&abs(target.z-p->z)<512){lara->health=(int16_t)(lara->health-20);g->attack=1;}
  break;
 case 33:p->goal=2;g->local=0;if(p->animation==base+52&&!frame)advance=1;break;
 case 34:g->local=6;break;
 case 36:case 37:{int dx=m->x-p->x,dy=m->y-p->y,dz=m->z-p->z;int distance=(int)sqrt((double)dx*dx+(double)dy*dy+(double)dz*dz);g->max_turn=0;if(distance<=8){p->x=m->x;p->y=m->y;p->z=m->z;}else {p->x+=dx*8/distance;p->y+=dy*8/distance;p->z+=dz*8/distance;}p->yaw=(int16_t)(p->yaw+clamp((int16_t)(m->yaw-p->yaw),-512,512));break;}
 }
 if(heavy){tr4g_heavy_trigger(w,lara,floor_record_at(w,target.room,target.x,target.y,target.z),0);advance=1;}
 if(advance){g->flags&=~8;g->has_marker=0;g->sequence=(int16_t)(g->sequence+advance);g->ai_bits=16;}
 tr4g_creature_tilt(item,tilt);tr4g_creature_joint(item,0,torso);tr4g_creature_joint(item,1,pitch);tr4g_creature_joint(item,2,head);tr4g_creature_joint(item,3,pitch);
 if(p->state<15&&p->state!=5){int result=tr4g_guide_vault(w,item,info.box,turn,w->flip_status),offset=-1,state=0;switch(result){case 2:offset=29;state=19;break;case 3:offset=28;state=18;break;case 4:offset=27;state=17;break;case -2:offset=42;state=23;break;case -3:offset=41;state=24;break;case -4:offset=35;state=25;break;}if(offset>=0){g->max_turn=0;guide_animation(w,p,base,offset,state);}}
 else tr4g_guide_move(w,item,info.box,turn,w->flip_status);
}
