/* Tomb of Seth's guide, original 405fa0. Actor 37 is independent of Von Croy. */
static void cave_torch_flame(Tr4GWorld *w,Tr4GItem *i,const Tr4GPlayer *lara,int random){
 if(!w->effects_enabled||w->nflames>=32||!w->collision_models||w->collision_models[37].count!=25)return;
 const Tr4GCollisionModel *model=&w->collision_models[37];int32_t bones[24*4];memcpy(bones,model->bones,sizeof bones);bones[6*4]|=12;bones[20*4]|=12;
 int32_t point[3]={0,20,200};if(!tr4g_joint_point(w,&i->pose,bones,i->guide.joints,18,point))return;
 Tr4GFlame *f=&w->flames[w->nflames++];memset(f,0,sizeof *f);
 f->x=point[0];f->y=point[1];f->z=point[2];
 f->room=i->pose.room;f->size=1;f->type=0;f->radius=15;f->red=255-((random>>4)&31);f->green=192-((random>>6)&31);f->blue=random&63;
 tr4g_sound_emit(w,150,&i->pose,0);
 tr4g_fire_spark(w,lara,f->x,f->y-40,f->z,7);
 int frame=i->pose.frame-w->animations[i->pose.animation].base;
 if(i->pose.animation==w->object_animation[37]+61&&frame>32&&frame<42)tr4g_fire_spark(w,lara,f->x+(random&63)-32,f->y+((random>>3)&63)-128,f->z+((random>>6)&63)-32,1);
}
static void cave_ignition(Tr4GWorld *w,Tr4GItem *i,const Tr4GPlayer *lara,int frame,int random){
 if(!w->effects_enabled||!w->collision_models||w->collision_models[37].count!=25)return;
 int32_t bones[96];memcpy(bones,w->collision_models[37].bones,sizeof bones);bones[24]|=12;bones[80]|=12;
 int32_t point[3]={30,80,50};if(!tr4g_joint_point(w,&i->pose,bones,i->guide.joints,15,point))return;
 int spark=(frame>79&&frame<84)||(frame>159&&frame<164),smoke=(frame>83&&frame<94)||(frame>163&&frame<181);
 if(!spark&&!smoke)return;
 if(spark)tr4g_ignition_spark(w,lara,point[0],point[1],point[2]);
 if(smoke)tr4g_fire_spark(w,lara,point[0]+(random&63)-64,point[1]+((random>>5)&63)-96,point[2]+((random>>10)&63)-64,7);
 if(w->nflames<32){Tr4GFlame *f=&w->flames[w->nflames++];memset(f,0,sizeof *f);f->x=point[0]-(smoke?32:0);f->y=point[1]-(smoke?64:0);f->z=point[2]-(smoke?32:0);f->room=i->pose.room;f->radius=10;
  if(spark){f->red=random&31;f->green=96-((random>>6)&31);f->blue=128-((random>>4)&31);}
  else{f->red=192-((random>>4)&31);f->green=128-((random>>6)&31);f->blue=random&31;}
 }
}
static void cave_marker(Tr4GWorld *w,Tr4GItem *i){
 Tr4GGuide *g=&i->guide;Tr4GPlayer *p=&i->pose;g->ai_bits=16;
 if(!g->has_marker||g->marker.object!=402)tr4g_guide_ai_marker(w,i,402,w->flip_status);
 else if(abs(g->marker.x-p->x)<640&&abs(g->marker.y-p->y)<640&&abs(g->marker.z-p->z)<640){g->flags|=8;g->ai_bits=0;}
}
void tr4g_cave_guide_tick(Tr4GWorld *w,Tr4GItem *i,Tr4GPlayer *lara){
 if(!i->active||i->hidden||(i->flags&0x8000))return;
 tr4g_ground_creature_start(w,i);Tr4GGuide *g=&i->guide;Tr4GPlayer *p=&i->pose;if(!g->nav.nodes)return;
 int base=w->object_animation[37],frame=p->frame-w->animations[p->animation].base;
 if(g->once==2)cave_torch_flame(w,i,lara,guide_random(w));
 cave_marker(w,i);Tr4GAiMarker *m=&g->marker;
 int dx=lara->x-p->x,dz=lara->z-p->z,la=(int16_t)(-target_angle(w,dz,dx)-p->yaw);
 int ld=abs(dx)>32000||abs(dz)>32000?INT_MAX:dx*dx+dz*dz,ahead=abs(la)<16384;
 int distance=abs(dx)>abs(dz)?abs(dx)+abs(dz)/2:abs(dz)+abs(dx)/2;
 int lp=(int16_t)-target_angle(w,distance,p->y-lara->y),enemy=-1,best=INT_MAX;
 if(p->state<4||p->state==31)for(unsigned j=0;j<w->nitems;j++){
  Tr4GItem *other=w->items+j;if(other==i||other->object==37||!other->active||other->hidden||!other->guide.nav.nodes||other->pose.health<=0)continue;
  int x=other->pose.x-p->x,y=abs(other->pose.y-p->y),z=other->pose.z-p->z;
  if(y>512||abs(x)>32000||abs(z)>32000)continue;int d=x*x+z*z;
  if(d<best&&d<0x400000&&(y<256||ld<0x400000||other->object==91)){best=d;enemy=(int)j;}
 }
 Tr4GPlayer target=*lara;if(g->has_marker)target=(Tr4GPlayer){.x=m->x,.y=m->y,.z=m->z,.yaw=m->yaw,.room=m->room};
 if(enemy>=0)target=w->items[enemy].pose;
 Tr4GAiInfo info=tr4g_guide_ai(w,i,&target,enemy<0&&!g->has_marker,w->flip_status);
 guide_mood(w,i,&target,info,w->flip_status);int turn=tr4g_creature_turn(w,i,g->max_turn);
 int torso=0,pitch=0,head=0,tilt=0,advance=0,heavy=0,flags=g->has_marker?m->flags:0,progress=(int8_t)w->tutorial.progress;
 switch(p->state){
 case 1:
  g->nav.flags&=~8;g->attack=0;g->max_turn=0;head=info.angle>>1;
  if(ahead){torso=head=la>>1;pitch=lp>>1;}else if(info.ahead){torso=head;pitch=info.xangle>>1;}
  if(g->required)p->goal=g->required;
  else if(progress<g->sequence&&g->once==2)p->goal=1;
  else if((g->flags&8)&&enemy<0){
   if(!flags)advance=1;
   else if(info.distance>0x4000){g->max_turn=0;g->required=info.ahead?41:42;}
   else if(flags==2)p->goal=g->required=38;
   else if(flags==32)p->goal=g->required=37;
   else if(flags==40&&ld<0x400000)p->goal=g->required=39;
   else if(flags==16&&ld<0x400000)p->goal=g->required=36;
   else if(flags==4&&ld<0x400000){p->goal=36;g->required=43;}
   else if(flags==62){i->active=0;i->status=3;i->hidden=1;}
  }else if(g->mesh_swap==0x40000)p->goal=40;
  else if(enemy>=0&&info.distance<0x100000){if(info.bite)p->goal=31;}
  else if(g->has_marker||info.distance>0x400000)p->goal=2;
  break;
 case 2:
  g->nav.flags&=~8;g->max_turn=1274;if(ahead)head=la;else if(info.ahead)head=info.angle;
  if(g->once==1){p->goal=1;g->required=11;}
  else if(g->flags&8){if(!flags)advance=1;else p->goal=1;}
  else if(progress<g->sequence)p->goal=1;
  else if(enemy>=0&&(info.distance<0x200000||(!(g->mesh_swap&0x40000)&&info.distance<0x900000)))p->goal=1;
  else if(!g->has_marker){if(info.distance<0x400000)p->goal=1;else if(info.distance>0x1000000)p->goal=3;}
  else if(progress>g->sequence&&ld>0x400000)p->goal=3;
  break;
 case 3:
  if(info.ahead)head=info.angle;g->max_turn=2002;tilt=turn/2;
  if(info.distance<0x400000||progress<g->sequence)p->goal=1;
  else if(g->flags&8){if(!flags)advance=1;else p->goal=1;}
  else if(enemy>=0&&(info.distance<0x200000||(!(g->mesh_swap&0x40000)&&info.distance<0x900000)))p->goal=1;
  break;
 case 22:g->max_turn=0;if(info.angle< -256)p->yaw=(int16_t)(p->yaw-399);break;
 case 35:g->max_turn=0;if(info.angle>256)p->yaw=(int16_t)(p->yaw+399);break;
 case 31:
  if(info.ahead){torso=head=info.angle>>1;pitch=info.xangle>>1;}g->max_turn=0;p->yaw=(int16_t)(p->yaw+clamp(info.angle,-1274,1274));
  if(!g->attack&&enemy>=0&&frame>15&&frame<26&&abs(target.x-p->x)<512&&abs(target.y-p->y)<=512&&abs(target.z-p->z)<512){w->items[enemy].pose.health-=20;w->items[enemy].hit=1;g->attack=1;tr4g_guide_blood(w,i);}
  break;
 case 11:
  cave_ignition(w,i,lara,frame,guide_random(w));
  if(frame==32)g->mesh_swap|=0x8000;
  if(frame==216)g->mesh_swap&=~0x8000u;
  if(frame>163&&frame<181)g->once=2;
  break;
 case 38:
  if(!frame){p->x=m->x;p->y=m->y;p->z=m->z;}
  else if(frame==42){heavy=1;p->yaw=m->yaw;}
  else if(frame<42){int angle=(int16_t)(m->yaw-p->yaw);if(abs(angle)>364)p->yaw=(int16_t)(p->yaw+(angle<0?-364:364));}
  break;
 case 41:case 42:{
  g->max_turn=0;int x=m->x-p->x,y=m->y-p->y,z=m->z-p->z;int d=(int)sqrt((double)x*x+(double)y*y+(double)z*z);
  if(d<=15){p->x=m->x;p->y=m->y;p->z=m->z;}else{p->x+=x*15/d;p->y+=y*15/d;p->z+=z*15/d;}
  p->yaw=(int16_t)(p->yaw+clamp((int16_t)(m->yaw-p->yaw),-1820,1820));break;}
 case 39:
  if(frame<20){int angle=(int16_t)(m->yaw-p->yaw);if(abs(angle)>364)p->yaw=(int16_t)(p->yaw+(angle<0?-364:364));}
  else if(frame==20){heavy=1;p->goal=1;}
  else if(frame==70&&p->room==70){g->mesh_swap|=0x200000;g->required=3;tr4g_sound_emit(w,194,p,0);}
  break;
 case 36:case 43:{
  int angle=(int16_t)(m->yaw-p->yaw);if(abs(angle)>364)p->yaw=(int16_t)(p->yaw+(angle<0?-364:364));
  if(g->required==43)p->goal=43;
  else if(p->animation!=base+57&&p->frame==w->animations[p->animation].end-20){heavy=1;p->goal=1;}
  break;}
 case 37:
  if(!frame){p->x=m->x;p->y=m->y;p->z=m->z;p->yaw=m->yaw;p->pitch=p->roll=0;advance=1;}
  else if(frame==35){g->mesh_swap&=~0x40000u;for(unsigned j=w->nitems;j>0;j--){Tr4GItem *other=w->items+j-1;if(other->pose.room==p->room&&other->object>=427&&other->object<=455&&(other->pose.x>>10)==(p->x>>10)&&(other->pose.z>>10)==(p->z>>10)){other->aux[2]=-3;break;}}}
  g->once=1;break;
 case 40:
  g->nav.flags&=~8;g->max_turn=1274;if(ahead)head=la;else if(info.ahead)head=info.angle;
  if(g->flags&8){if(!flags)advance=1;else if(flags==42)heavy=2;else if(i->trigger>999){i->active=0;i->hidden=1;i->status=2;i->flags|=0x100;}else p->goal=1;}
  break;
 }
 if(heavy){tr4g_heavy_trigger(w,lara,heavy==2?floor_record_at(w,m->room,m->x,m->y,m->z):floor_record_at(w,p->room,p->x,p->y,p->z),0);advance=1;}
 if(advance){g->flags&=~8;g->has_marker=0;g->sequence++;g->ai_bits=16;}
 tr4g_creature_tilt(i,tilt);tr4g_creature_joint(i,0,torso);tr4g_creature_joint(i,1,pitch);tr4g_creature_joint(i,2,head);tr4g_creature_joint(i,3,pitch);
 tr4g_guide_move(w,i,info.box,turn,w->flip_status);
}
