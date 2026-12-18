/* Boolean part of LOS 44bbe0. Test each side of each crossed sector edge,
   retaining the room reached on the last axis for the endpoint test. */
static int los_axis(const Tr4GWorld *w,const Tr4GCameraPoint *a,const Tr4GCameraPoint *b,int along_z,int *end_room){
 int start=along_z?a->z:a->x,end=along_z?b->z:b->x,span=end-start;
 if(!span)return 1;
 int sideways=((along_z?b->x-a->x:b->z-a->z)*1024)/span,vertical=((b->y-a->y)*1024)/span;
 int step=span>0?1:-1,edge=span>0?(start|1023):(start&~1023);
 int y=a->y+mul_shift(edge-start,vertical,10);
 int side=(along_z?a->x:a->z)+mul_shift(edge-start,sideways,10),room=a->room;
 for(;step>0?edge<end:edge>end;edge+=step*1024,side+=step*sideways,y+=step*vertical){
  for(int j=0;j<2;j++){
   int at=edge+j*step;Tr4GQuery q=tr4g_query(w,room,along_z?side:at,y,along_z?at:side);
   if(y>q.floor||y<q.ceiling)return 0;
   room=q.room;
  }
 }
 *end_room=room;return 1;
}
static int seth_targetable(const Tr4GWorld *w,const Tr4GPlayer *s,const Tr4GPlayer *p,Tr4GAiInfo info,int y_offset){
 if(!info.ahead||p->health<=0)return 0;
 Tr4GCameraPoint a={s->x,s->y+y_offset+((frame_bound(w,s,2)*3+frame_bound(w,s,3))>>2),s->z,s->room};
 Tr4GCameraPoint b={p->x,p->y+((frame_bound(w,p,2)*3+frame_bound(w,p,3))>>2),p->z,p->room};
 int room=a.room,z_first=abs(b.z-a.z)<=abs(b.x-a.x);
 if(!los_axis(w,&a,&b,z_first,&room)||!los_axis(w,&a,&b,!z_first,&room))return 0;
 Tr4GQuery q=tr4g_query(w,room,b.x,b.y,b.z);return b.y>=q.ceiling&&b.y<=q.floor;
}
static void bolt_angles(const Tr4GWorld *w,int dx,int dy,int dz,int16_t *yaw,int16_t *pitch){
 *yaw=(int16_t)-target_angle(w,dz,dx);
 while((int16_t)dx!=dx||(int16_t)dy!=dy||(int16_t)dz!=dz){dx>>=2;dy>>=2;dz>>=2;}
 int horizontal=(int)sqrt((double)dx*dx+(double)dz*dz);
 *pitch=(int16_t)target_angle(w,horizontal,dy);
}
static void seth_bolt(Tr4GWorld *w,Tr4GItem *i,int joint,int type){
 const Tr4GPlayer *s=&i->pose;Tr4GCollisionModel *model=&w->collision_models[45];Tr4GMatrix matrices[32];
 if(joint>=model->count||!tr4g_model_pose(w,s,&model->bones[0][0],model->count,matrices))return;
 const float *m=matrices[joint].m;int x=joint==13?-16:16;
 /* 410530 uses the joint point (x,200,32) and a second point 200
    units further along the same local Y axis. */
 FixedMatrix orientation=identity();
 rotate(w,&orientation,s->yaw,1);rotate(w,&orientation,s->pitch,0);rotate(w,&orientation,s->roll,2);
 float hand[3],tip[3];int pos[3],dir[3];
 for(int a=0;a<3;a++){
  hand[a]=m[a]*x+m[4+a]*200+m[8+a]*32+m[12+a];tip[a]=hand[a]+m[4+a]*200;
 }
 for(int a=0;a<3;a++){
  const int32_t *row=&orientation.m[a*4];
  pos[a]=(int)floorf((row[0]*hand[0]+row[1]*hand[1]+row[2]*hand[2])/16384.f);
  dir[a]=(int)floorf((row[0]*tip[0]+row[1]*tip[1]+row[2]*tip[2])/16384.f)-pos[a];
 }
 for(unsigned j=0;j<24;j++)if(!w->horus_effects.bolts[j].active){
  Tr4GSethBolt *b=&w->horus_effects.bolts[j];*b=(Tr4GSethBolt){.active=1,.type=(uint8_t)type,.room=s->room};
  b->x=s->x+pos[0];b->z=s->z+pos[2];
  b->y=s->y+pos[1]-(guide_random(w)&63)-32;
  bolt_angles(w,dir[0],dir[1],dir[2],&b->yaw,&b->pitch);
  guide_random(w);b->speed=(int16_t)((guide_random(w)&31)+(type?32:96));break;
 }
}
static void seth_attack(Tr4GWorld *w,Tr4GItem *i,unsigned tick){
 int charge=++i->aux[0],state=i->pose.state;
 if(state==11||state==15){
  if(charge>=96&&charge<=99)seth_bolt(w,i,13,0);
  else if(charge>=122&&charge<=125)seth_bolt(w,i,17,0);
 }else if(state==12){
  if(((charge>=60&&charge<=74)||(charge>=112&&charge<=124))&&((tick*4)&4)){seth_bolt(w,i,13,0);seth_bolt(w,i,17,0);}
 }else if(state==13&&charge==102)seth_bolt(w,i,13,1);
}
static void seth_impact(Tr4GWorld *w,Tr4GSethBolt *b,int hit){
 for(int j=0;j<16;j++)if(!w->horus_effects.waves[j].life){
  Tr4GHorusWave *wave=&w->horus_effects.waves[j];
  *wave=(Tr4GHorusWave){.x=b->x,.y=b->y,.z=b->z,.room=b->room,.type=b->type,.life=b->type?24:16,
    .inner=hit?(b->type?48:24):32,.outer=hit?(b->type?240:88):160,.speed=hit&&!b->type?48:64,
    .harmful=(uint8_t)((hit!=b->type)&&!(w->rooms[b->room].flags&32))};
  Tr4GPlayer position={.x=b->x,.y=b->y,.z=b->z,.room=b->room};tr4g_sound_emit(w,251,&position,0);break;
 }
 if(hit&&b->type)w->horus_effects.burning=1;
 b->active=0;
}
void tr4g_seth_bolts_tick(Tr4GWorld *w,Tr4GPlayer *p){
 for(int j=0;j<24;j++){
  Tr4GSethBolt *b=&w->horus_effects.bolts[j];if(!b->active)continue;
  if(b->speed<(b->type?256:192)){
   int16_t yaw,pitch;bolt_angles(w,p->x-b->x,p->y-256-b->y,p->z-b->z,&yaw,&pitch);
   int dy=(uint16_t)yaw-(uint16_t)b->yaw,dp=(uint16_t)pitch-(uint16_t)b->pitch,limit=b->type?512:768;
   if(abs(dy)>32768)dy=-dy;
   if(abs(dp)>32768)dp=(uint16_t)b->pitch-(uint16_t)yaw; /* 436aa9 uses target yaw. */
   b->yaw=(int16_t)(b->yaw+clamp(dy>>3,-limit,limit));b->pitch=(int16_t)(b->pitch+clamp(dp>>3,-limit,limit));b->speed+=3;
  }
  b->roll=(int16_t)(b->roll+16*b->speed);
  int forward=mul_shift(tr4g_cos(w,b->pitch),b->speed,14);
  int x=b->x+mul_shift(tr4g_sin(w,b->yaw),forward,14),y=b->y+mul_shift(tr4g_sin(w,-b->pitch),b->speed,14),z=b->z+mul_shift(tr4g_cos(w,b->yaw),forward,14);
  Tr4GQuery q=tr4g_query(w,b->room,x,y,z);
  if(y>=q.floor||y<=q.ceiling){seth_impact(w,b,0);continue;}
  b->x=x;b->y=y;b->z=z;
  int dx=p->x-x,dz=p->z-z,dy=y-p->y;
  if(abs(dx)<=200&&abs(dz)<=200&&dx*dx+dz*dz<=40000&&dy>=frame_bound(w,p,2)&&dy<=frame_bound(w,p,3)+100){
   seth_impact(w,b,1);continue;
  }
  b->room=(int16_t)q.room;
 }
 for(int j=0;j<16;j++){
  Tr4GHorusWave *a=&w->horus_effects.waves[j];if(!a->life||!--a->life)continue;
  a->outer+=a->speed;a->inner+=a->speed>>1;a->speed-=a->speed>>4;
  if(!a->harmful||p->health<=0||a->y<=p->y+frame_bound(w,p,2)||a->y>=p->y+frame_bound(w,p,3)+256)continue;
  int dx=p->x-a->x,dz=p->z-a->z,d=(int)sqrt((double)dx*dx+(double)dz*dz);
  if(d>a->inner&&d<a->outer)p->health-=a->speed>>3;
 }
 if(w->horus_effects.burning){
  int surface=tr4g_water_height(w,p->room,p->x,p->z);
  if(surface!=TR_NO_HEIGHT&&p->y>surface)w->horus_effects.burning=0;
  else{tr4g_sound_emit(w,150,p,0);p->health-=7;}
 }
}
/* Seth 410c90, shared ground movement 441230. */
void tr4g_horus_seth_tick(Tr4GWorld *w,Tr4GItem *i,Tr4GPlayer *lara){
 if(!i->active||i->hidden)return;
 tr4g_ground_creature_start(w,i);Tr4GGuide *g=&i->guide;if(!g->nav.nodes)return;
 Tr4GPlayer *s=&i->pose;int base=w->object_animation[45],turn=0;
 int dx=mul_shift(tr4g_sin(w,s->yaw),870,14),dz=mul_shift(tr4g_cos(w,s->yaw),870,14);
 int ceiling=tr4g_query(w,s->room,s->x,s->y,s->z).ceiling,front[3];
 for(int j=0;j<3;j++)front[j]=tr4g_query(w,s->room,s->x+(j+1)*dx,s->y,s->z+(j+1)*dz).floor;
 int leap=(s->y<front[0]-384||s->y<front[1]-384)&&(front[2]==TR_NO_HEIGHT||abs(s->y-front[2])<256);
 int rear=tr4g_query(w,s->room,s->x-dx,s->y,s->z-dz).floor;
 int box=guide_box(w,s->room,s->x,s->z);
 if(s->health<=0)s->health=0;
 else{
  Tr4GAiInfo info=tr4g_guide_ai(w,i,lara,1,w->flip_status);box=info.box;
  creature_mood(w,i,lara,info,w->flip_status,0,lara->health<=0);
  turn=tr4g_creature_turn(w,i,g->max_turn);
  int d=info.distance,frame=s->frame-w->animations[s->animation].base;
  switch(s->state){
  case 1:
   g->nav.flags&=~8;g->attack=0;
   if(g->required)s->goal=g->required;
   else if(d<0x100000&&info.bite)s->goal=8;
   else if(lara->y<s->y-1024){if(g->flags&8)s->goal=14;else{g->ai_bits=2;g->flags|=16;s->goal=2;}}
   else if(d<0x640000&&info.ahead&&(guide_random(w)&1)&&seth_targetable(w,s,lara,info,0)){i->aux[0]=0;s->goal=11;}
   else if(ceiling!=TR_NO_HEIGHT&&ceiling<s->y-1792&&rear!=TR_NO_HEIGHT&&rear>s->y-1024&&(guide_random(w)&1)){
    if(seth_targetable(w,s,lara,info,-1536)){i->aux[0]=0;s->goal=12;}else s->goal=2;
   }else if(d<0x900000&&abs(info.angle)<6144&&info.bite&&seth_targetable(w,s,lara,info,0))s->goal=4;
   else if(d<0x1000000&&abs(info.angle)<8192&&rear!=TR_NO_HEIGHT&&rear>=s->y-256&&seth_targetable(w,s,lara,info,0)){i->aux[0]=0;s->goal=13;}
   else s->goal=leap?5:2;
   break;
  case 2:case 3:
   g->max_turn=s->state==2?1274:2002;
   if((info.ahead&&d<0x1000000)||leap||(g->flags&8))s->goal=1;
   else if(s->state==2&&d>0x900000)s->goal=3;
   else if(s->state==3&&d<0x900000)s->goal=2;
   break;
  case 4:
   if(leap&&s->animation==base+15&&!frame){g->nav.flags|=8;g->max_turn=0;}
   if(!g->attack&&s->animation==base+16){
    if(i->touch_bits&0xe000){lara->health-=200;g->attack=1;}
    if(i->touch_bits&0xe0000){lara->health-=200;g->attack=1;}
   }
   break;
  case 5:g->nav.flags|=8;g->max_turn=0;break;
  case 7:if(s->animation==base+17&&s->frame==w->animations[s->animation].end&&(guide_random(w)&1))g->required=10;break;
  case 8:
   g->max_turn=0;s->yaw=(int16_t)(s->yaw+clamp(info.angle,-546,546));
   if(!g->attack&&i->touch_bits&&frame>15&&frame<26){
    int alive=lara->health>0;lara->health-=250;g->attack=1;
    if(alive&&lara->health<=0){
     /* 411440 calls CreatureKill(14,9,443) and returns before CreatureAnimation. */
     int goal=s->goal;set_animation(w,s,base+14);s->state=9;s->goal=(int16_t)goal;
     set_animation(w,lara,443);lara->state=lara->goal=8;
     lara->x=s->x;lara->y=s->y;lara->z=s->z;lara->room=s->room;
     lara->pitch=s->pitch;lara->yaw=s->yaw;lara->roll=s->roll;
     lara->gravity=lara->speed=lara->fall=0;lara->gun_status=1;
     w->camera_script.forced_position[0]=s->x+(tr4g_sin(w,s->yaw)>>3);
     w->camera_script.forced_position[1]=s->y-1024;
     w->camera_script.forced_position[2]=s->z+(tr4g_cos(w,s->yaw)>>3);
     w->camera_script.forced_position[3]=s->room;return;
    }
   }
   break;
  case 11:case 12:case 13:case 15:
   if(s->state==15)g->target[1]=lara->y;
   g->max_turn=0;s->yaw=(int16_t)(s->yaw+clamp(info.angle,-546,546));seth_attack(w,i,lara->ticks);
   break;
  case 14:
   if(s->animation!=base+26){g->nav.fly=16;s->gravity=0;g->max_turn=0;g->target[1]=lara->y;s->yaw=(int16_t)(s->yaw+clamp(info.angle,-546,546));}
   if(lara->y>g->floor-512){g->nav.fly=0;s->gravity=1;if(s->y>=g->floor)s->goal=1;}
   else if(seth_targetable(w,s,lara,info,0)){i->aux[0]=0;s->goal=15;}
   break;
  }
 }
 i->touch_bits=0;i->hit=0;tr4g_guide_move(w,i,box,turn,w->flip_status);
}
