/* Owned Tony controller, hand flames and fireball creation. */
static void world_tony_fire(Tr3Home *h,const Tr3HomeItem *p,int type,const int point[3],int room,int yaw,int speed){
 HomeWorld *w=h->level->home_world;int v[3],fall=0;
 if(type<3){creature_point(h,p,type==0?10:13,0,0,0,v);if(type<2){yaw=p->yaw;speed=0;fall=-16;}else{speed=160;fall=-32-(tr3_nav_random(&w->control_random)&7);}}
 else {memcpy(v,point,12);switch(type){
 case 4:speed+=(tr3_nav_random(&w->control_random)&3);yaw=tr3_nav_random(&w->control_random)*2;fall=(tr3_nav_random(&w->control_random)&3)-2;break;
 case 5:speed=(tr3_nav_random(&w->control_random)&7)+48;yaw+=(tr3_nav_random(&w->control_random)&8191)+28672;fall=-16-(tr3_nav_random(&w->control_random)&15);break;
 case 3:speed=0;fall=(tr3_nav_random(&w->control_random)&3)+4;break;
 default:speed=(tr3_nav_random(&w->control_random)&31)+32;yaw=tr3_nav_random(&w->control_random)*2;fall=-32-(tr3_nav_random(&w->control_random)&31);break;
 }}
 int id=tr3_effect_slot_create(&w->effects);if(id<0)return;Tr3GunShell *b=w->shells+id;w->effects.object[id]=283;
 b->x=v[0];b->y=v[1];b->z=v[2];b->room=(int16_t)room;b->yaw=(int16_t)yaw;b->fall=(int16_t)fall;b->speed=(int16_t)speed;b->object=283;b->shade=0x4210;
 /* The final two shorts are original flag1 (type) and flag2 (acceleration). */
 b->direction=(int16_t)type;int acceleration=(tr3_nav_random(&w->control_random)&3)+1;b->pad=(int16_t)(type==5?2*acceleration:type==2?0:acceleration);
}
void tr3_home_tony_fire(Tr3Home *h,int type,const int point[3],int room,int yaw,int speed){world_tony_fire(h,NULL,type,point,room,yaw,speed);}
static void world_tony_hand(Tr3Home *h,int index,int node){
 HomeWorld *w=h->level->home_world;Tr3HomeItem *p=w->items+index;if(abs(h->x-p->x)>16384 || abs(h->z-p->z)>16384)return;Tr3Spark s={0};
#define R() tr3_nav_random(&w->control_random)
 s.on=1;s.sr=255;s.sg=(R()&31)+48;s.sb=48;s.dr=(R()&63)+192;s.dg=(R()&63)+128;s.db=32;s.fade=(R()&3)+12;s.fade_black=8;s.life=s.start_life=(R()&7)+24;s.blend=2;s.dynamic=255;
 s.x=(R()&15)-8;s.z=(R()&15)-8;s.vx=(R()&255)-128;s.vy=-16-(R()&15);s.vz=(R()&255)-128;s.friction=5;s.flags=0x128a;
 if(R()&1){s.flags|=16;s.rotation=R()&4095;int negative=R()&1,amount=(R()&15)+16;s.rotation_speed=negative?-amount:amount;}
 s.gravity=-16-(R()&31);s.max_y=-16-(R()&7);s.fx=(uint8_t)index;s.pad[0]=(uint8_t)node;s.scalar=1;
 for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *q=h->level->sequences.data+8*i;if(tr3_u32(q)==296)s.sprite=(uint8_t)tr3_i16(q+6);}
 int size=(R()&31)+64;s.sw=s.sh=s.width=s.height=size;s.dw=s.dh=size>>2;
#undef R
 if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
}
static void world_tony_burst(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;Tr3Tony *b=&w->tony;int count=b->explode;
 if(p->health<=0 && (count==1 || count==15 || count==25 || count==35 || count==45 || count==55)){
  int x=p->x+(tr3_nav_random(&w->draw_random)&1023)-512,y=p->y-(tr3_nav_random(&w->draw_random)&1023)-256,z=p->z+(tr3_nav_random(&w->draw_random)&1023)-512;
  Tr3TonyRing *ring=b->ring+b->rings++;ring->x=x;ring->y=y;ring->z=z;ring->on=1;
  for(int i=0;i<3;i++)tr3_home_explosion(h,x,y,z,3,i?-1:-2,p->object==57?2:0,0);world_sound(h,76,p->room,p->x,p->y,p->z,0x800004);
 }
 const int radius[]={1600,5600,6400,5600,1600},end[]={-7680,-4224,-768,2688,6144},start[]={-1536,-1152,-768,-384,0};
 for(int i=0;i<5;i++)if(count<128){b->radius[i]=(radius[i]*count>>7)+(radius[i]>>4);b->height[i]=start[i]+((end[i]-start[i])*count>>7);}
 if(count<=64)for(int row=0;row<5;row++)for(int j=0;j<8;j++){
  Tr3TonyShield *v=b->shield+8*row+j;int angle=((b->phase&63)*8+j*512)&4095;
  v->x=(int16_t)(tr3_visual_trig[angle*2]*b->radius[row]>>11);v->y=(int16_t)b->height[row];v->z=(int16_t)(tr3_visual_trig[angle*2+1]*b->radius[row]>>11);
  if(row && row!=4 && count<64){int r=(tr3_nav_random(&w->draw_random)&31)+224,g=(tr3_nav_random(&w->draw_random)&63)+(r>>2),blue=tr3_nav_random(&w->draw_random)&63;
   int scale=p->health>0?128-count:64-count,shift=p->health>0?7:6;r=r*scale>>shift;g=g*scale>>shift;blue=blue*scale>>shift;v->colour=p->object==57?(uint32_t)(blue|(r<<8)|(g<<16)):(uint32_t)(r|(g<<8)|(blue<<16));
  }else v->colour=0;
 }
}
static void world_tony_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c || (!c->enabled && !creature_enable_jungle(h,c,0)))return;
 Tr3HomeItem *p=w->items+index;Tr3Tony *b=&w->tony;const uint8_t *model=tr3_model(h->level,73);if(!model)return;p->status=1;int turn=0,head=0,pitch=0;
 if(p->health<=0){
  if(p->state!=6){p->animation=tr3_u16(model+16)+6;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=6;}
  int first=tr3_i16(h->level->animations.data+32*p->animation+16);
  if(p->frame-first>110){p->visual_active=1;p->frame=first+110;
   if(!b->explode){b->rings=0;for(int i=0;i<6;i++){Tr3TonyRing *r=b->ring+i;r->on=0;r->life=32;r->speed=128+32*i;r->radius=512;r->xrot=(tr3_nav_random(&w->control_random)&511)-256;r->xrot&=4095;r->zrot=(tr3_nav_random(&w->control_random)&511)-256;r->zrot&=4095;}
    if(!b->dropped){if(c->carried>=0){Tr3HomeItem *q=w->items+c->carried;q->x=p->x;q->y=p->y;q->z=p->z;q->room=p->room;world_activate(w,q);q->status=0;world_link_room(w,q);c->carried=-1;}b->dropped=1;}
   }
   if(b->explode<256)b->explode++;
   if(b->explode>128 && b->rings==6 && !b->ring[5].on){p->health=-16384;p->flags|=0x100;p->status=2;p->room=255;world_deactivate(w,p);world_link_room(w,p);c->enabled=0;b->dead=1;return;}
   world_tony_burst(h,p);return;
  }
 }else{
  int move=h->motion_valid?h->motion_angle:h->yaw,dx=h->x-p->x+((14*h->speed*sine(move))>>14)-((50*sine(p->yaw))>>14),dz=h->z-p->z+((14*h->speed*sine(move+16384))>>14)-((50*sine(p->yaw+16384))>>14);
  int horizontal=abs(dx)>abs(dz)?abs(dx)+(abs(dz)>>1):abs(dz)+(abs(dx)>>1),dy=p->y-h->y;
  if(h->state==71 || h->state==72 || h->state==80 || h->state==81 || h->state==84 || h->state==85)dy-=384;
  int aim=(int16_t)(tr3_angle(dz,dx)-p->yaw),aim_pitch=(int16_t)tr3_angle(horizontal,dy);
  if(p->item_flags[3]){c->target[0]=h->x;c->target[2]=h->z;turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,h->x,h->z,c->max_turn);}
  int64_t ax=h->x-p->x,az=h->z-p->z;
  Tr3TonyDecision t={.state=p->state,.goal=p->goal,.stage=p->item_flags[3],.alternate=p->item_flags[0],.max_turn=c->max_turn,.health=p->health,.frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16),.in_range=ax*ax+az*az<26214400,.phase=b->phase,.explode=b->explode,.head=aim,.pitch=aim_pitch};
  tr3_tony_decide(&t);p->goal=t.goal;p->item_flags[3]=t.stage;p->item_flags[0]=t.alternate;p->health=t.health;c->max_turn=t.max_turn;b->explode=t.explode;head=t.head;pitch=t.pitch;
  for(int type=0;type<3;type++)if(t.fire&(1u<<type))world_tony_fire(h,p,type,NULL,p->room,p->yaw,0);
 }
 if(p->state==3 || p->state==4 || p->state==5){
  const uint8_t *an=h->level->animations.data+32*p->animation;int fade=p->frame-tr3_i16(an+16);if(fade>16){fade=tr3_i16(an+18)-p->frame;if(fade>16)fade=16;}
  int random=tr3_nav_random(&w->control_random),colour[]={((31-((random>>4)&3))*fade)>>4,((24-((random>>6)&3))*fade)>>4,((random&7)*fade)>>4};
  for(int arm=0;arm<(p->state==3?1:2);arm++){int v[7];creature_point(h,p,arm?13:10,0,0,0,v);v[3]=12;memcpy(v+4,colour,12);if(h->light_sink)h->light_sink(h->sound_user,v);world_tony_hand(h,index,arm?4:5);}
 }
 if(b->explode && p->health>0){world_tony_burst(h,p);b->explode++;if(b->explode==32)world_flip(h);if(b->explode>64){b->rings=0;b->explode=0;}}
 int wanted[]={head>>1,pitch,head>>1};int *joints[]={&c->head,&c->flags,&p->age};
 for(int i=0;i<3;i++){int delta=(int16_t)(wanted[i]-*joints[i]);*joints[i]+=delta>910?910:delta< -910?-910:delta;if(*joints[i]>12288)*joints[i]=12288;if(*joints[i]< -12288)*joints[i]=-12288;}
 creature_move(h,c,turn);
}
Tr3Tony *tr3_home_tony(Tr3Home *h){HomeWorld *w=h->level->home_world;return w?&w->tony:NULL;}
void tr3_home_tony_pose(Tr3Home *h,unsigned index,int out[3]){HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,(int)index);out[0]=c?c->head:0;out[1]=c?c->flags:0;out[2]=w->items[index].age;}
void tr3_home_tony_point(Tr3Home *h,unsigned index,int joint,int out[3]){HomeWorld *w=h->level->home_world;creature_point(h,w->items+index,joint,0,0,0,out);}
void tr3_home_tony_rings(Tr3Home *h){
 HomeWorld *w=h->level->home_world;Tr3Tony *b=&w->tony;
 for(int i=0;i<6;i++){Tr3TonyRing *r=b->ring+i;if(!r->on)continue;if(!--r->life){r->on=0;continue;}r->radius=(int16_t)(r->radius+r->speed);
  for(int k=0;k<16;k++){int rad=k<8?r->radius:r->radius>>1,angle=((b->phase&63)*8+(k&7)*512)&4095;int16_t pos[]={(int16_t)(tr3_visual_trig[angle*2]*rad>>12),(int16_t)(tr3_visual_trig[angle*2+1]*rad>>12)};memcpy(r->vertices+8*k,pos,4);
   int red=tr3_nav_random(&w->draw_random)&31,blue=(tr3_nav_random(&w->draw_random)&63)+224,green=(tr3_nav_random(&w->draw_random)&63)+(blue>>2);uint32_t colour=(red*r->life>>5)|((green*r->life>>5)<<8)|((blue*r->life>>5)<<16);memcpy(r->vertices+8*k+4,&colour,4);
  }
 }
}
