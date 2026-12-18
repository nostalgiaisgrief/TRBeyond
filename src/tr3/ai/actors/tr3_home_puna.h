static void world_puna_burst(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;Tr3Tony *b=&w->tony;int count=b->explode;
 if(p->health<=0 && (count==1 || count==15 || count==25 || count==35 || count==45 || count==55)){
  int x=p->x+(tr3_nav_random(&w->draw_random)&1023)-512,y=p->y-(tr3_nav_random(&w->draw_random)&1023)-256,z=p->z+(tr3_nav_random(&w->draw_random)&1023)-512;
  Tr3TonyRing *ring=b->ring+b->rings++;ring->x=x;ring->y=y;ring->z=z;ring->on=1;
  for(int i=0;i<3;i++)tr3_home_explosion(h,x,y,z,3,i?-1:-2,2,0);world_sound(h,76,p->room,p->x,p->y,p->z,0x800004);
 }
 const int radius[]={1600,5600,6400,5600,1600},end[]={-7680,-4224,-768,2688,6144},start[]={-1536,-1152,-768,-384,0};
 for(int i=0;i<5;i++)if(count<128){b->radius[i]=(radius[i]*count>>7)+(radius[i]>>4);b->height[i]=start[i]+((end[i]-start[i])*count>>7);}
 for(int row=0;row<5;row++)for(int j=0;j<8;j++){
  Tr3TonyShield *v=b->shield+8*row+j;int angle=((b->phase&63)*8+j*512)&4095;
  v->x=(int16_t)(tr3_visual_trig[angle*2]*b->radius[row]>>11);v->y=(int16_t)b->height[row];v->z=(int16_t)(tr3_visual_trig[angle*2+1]*b->radius[row]>>11);
  if(row && row!=4 && count<64){int r=tr3_nav_random(&w->draw_random)&31,blue=(tr3_nav_random(&w->draw_random)&63)+224,g=(tr3_nav_random(&w->draw_random)&63)+(blue>>2);
   int scale=p->health>0?128-count:64-count,shift=p->health>0?7:6;r=r*scale>>shift;g=g*scale>>shift;blue=blue*scale>>shift;v->colour=(uint32_t)(r|(g<<8)|(blue<<16));
  }else v->colour=0;
 }
}
/* PunaControl 470b70 and summon reset 471a30, owned PC executable. */
static void world_puna_summon(Tr3Home *h){
 HomeWorld *w=h->level->home_world;Tr3Puna *b=&w->puna;int index=b->lizard_index;if((unsigned)index>=w->count)return;
 Tr3HomeItem *p=w->items+index;HomeCreature *c=monkey_creature(w,index);const uint8_t *model=tr3_model(h->level,35);if(!c || !model)return;
 p->object=35;p->room=b->lizard_room;p->x=61952;p->y=-5376;p->z=b->attack==1?62976:52736;p->yaw=b->attack==1?-32768:0;
 p->animation=tr3_u16(model+16);const uint8_t *a=h->level->animations.data+32*p->animation;p->frame=tr3_i16(a+16);p->state=p->goal=tr3_i16(a+6);
 p->required=p->pitch=p->roll=p->timer=p->flags=0;p->health=36;p->status=1;c->enabled=0;world_activate(w,p);creature_enable_jungle(h,c,1);
 int room=p->room;creature_sector(h,&room,p->x,p->y,p->z);p->room=room;p->linked_room=-1;world_link_room(w,p);b->lizard=1;
}
static void world_puna_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;Tr3Puna *b=&w->puna;Tr3Tony *fx=&w->tony;Tr3HomeItem *p=w->items+index;
 for(int n=0;n<3;n++)if(b->lights[n][0]){
  int blue,green,radius,red=0;
  if(n==2){if(!b->charge)continue;radius=(128-b->charge)>>1;if(radius>31)radius=31;if(radius<=0)continue;
   blue=(tr3_nav_random(&w->control_random)&7)+(b->attack?16:24);green=(tr3_nav_random(&w->control_random)&7)+(b->attack?24:16);red=radius>>2;
  }else{blue=(tr3_nav_random(&w->control_random)&7)+(n==1 && b->attack?8:16);green=(tr3_nav_random(&w->control_random)&7)+(n==1 && b->attack?16:8);radius=(tr3_nav_random(&w->control_random)&(n?7:3))+8;}
  int light[]={b->lights[n][0],b->lights[n][1],b->lights[n][2],radius,red,green,blue};if(h->light_sink)h->light_sink(h->sound_user,light);
 }
 HomeCreature *c=monkey_creature(w,index);if(!c || (!c->enabled && !creature_enable_jungle(h,c,0)))return;
 const uint8_t *model=tr3_model(h->level,36);if(!model)return;int old_yaw=p->yaw,turn=0;p->status=1;
 if(p->health<=0){
  if(p->state!=3){p->animation=tr3_u16(model+16)+3;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=3;b->wobble=1;}
  int first=tr3_i16(h->level->animations.data+32*p->animation+16);
  if(p->frame-first>119){p->visual_active=1;p->frame=first+120;b->wobble=-1;b->shield=0;
   if(!fx->explode){world_sound(h,106,p->room,p->x,p->y,p->z,0);fx->rings=0;for(int i=0;i<6;i++){Tr3TonyRing *r=fx->ring+i;r->on=0;r->life=32;r->speed=128+32*i;r->radius=512;r->xrot=((tr3_nav_random(&w->control_random)&511)-256)&4095;r->zrot=((tr3_nav_random(&w->control_random)&511)-256)&4095;}
    if(!fx->dropped){if(c->carried>=0){Tr3HomeItem *q=w->items+c->carried;q->x=p->x;q->y=p->y;q->z=p->z;q->room=p->room;world_activate(w,q);q->status=0;world_link_room(w,q);c->carried=-1;}fx->dropped=1;}
   }
   if(fx->explode<256)fx->explode++;
   if(fx->explode>128 && fx->rings==6 && !fx->ring[5].on){p->health=-16384;p->flags|=0x100;p->status=2;p->room=255;world_deactivate(w,p);world_link_room(w,p);c->enabled=0;fx->dead=1;return;}
   world_puna_burst(h,p);return;
  }
  p->roll=(int16_t)(tr3_nav_random(&w->control_random)%b->wobble-(b->wobble>>1));if(b->wobble<2048)b->wobble+=32;
 }else{
  if(p->hit)world_sound(h,361,p->room,p->x,p->y,p->z,0);
  int dx=h->x-p->x,dz=h->z-p->z;if(!b->started && (int32_t)((uint32_t)dx*dx+(uint32_t)dz*dz)<0x400000)b->started=1;
  int move=h->motion_valid?h->motion_angle:h->yaw;dx=creature_ai_delta(dx,h->speed,move,p->yaw,50);dz=creature_ai_delta(dz,h->speed,move+16384,p->yaw+16384,50);
  int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw);c->target[0]=h->x;c->target[2]=h->z;
  if(b->lizard && !p->state){int d=49152-(uint16_t)p->yaw;p->yaw=(int16_t)(abs(d)>182?p->yaw+(d>>3):49152);}else turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,h->x,h->z,c->max_turn);
  int joint[3],lara[3];creature_point(h,p,0,0,0,0,joint);bullet_lara_point(h,0,lara);int x=joint[0]-lara[0],z=joint[2]-lara[2],pitch=(int16_t)tr3_angle((int)sqrt((double)x*x+(double)z*z),joint[1]-lara[1]);coastal_joint_step(&p->item_flags[2],abs(pitch)<8192?pitch:0);
  Tr3PunaDecision d={.state=p->state,.goal=p->goal,.max_turn=c->max_turn,.yaw=p->yaw,.angle=angle,.ahead=angle> -16384 && angle<16384,.lara_health=h->health,.lara_x=h->x,.lara_z=h->z,.charge=b->charge,.attack=b->attack,.shots=b->shots,.started=b->started,.lizard=b->lizard,.shield=b->shield,.shield_hit=b->shield_hit};memcpy(d.target,b->target,12);memcpy(d.lara_joint,lara,12);
  tr3_puna_decide(&d);p->goal=d.goal;p->yaw=d.yaw;c->max_turn=d.max_turn;b->charge=d.charge;b->attack=d.attack;b->shots=d.shots;b->shield=d.shield;memcpy(b->target,d.target,12);coastal_joint_step(&p->item_flags[1],d.head);
 }
 p->item_flags[0]=(int16_t)(p->item_flags[0]+1274);creature_move(h,c,turn);
 if(old_yaw!=p->yaw){if(!b->turn_sound){world_sound(h,362,p->room,p->x,p->y,p->z,0x800004);b->turn_sound=1;}}else b->turn_sound=0;
}
/* TriggerPunaSparks 471350. Both beam layers call this with their clipped end. */
static void world_puna_spark(Tr3Home *h,const int point[3],int shield){
 if(abs(h->x-point[0])>20480 || abs(h->z-point[2])>20480)return;HomeWorld *w=h->level->home_world;Tr3Spark s={0};memcpy(w->puna.lights[1],point,12);
#define R() tr3_nav_random(&w->control_random)
 s.on=1;s.sr=s.sg=s.sb=255;int colour=(R()&127)+64;
 if(shield){s.dr=255;s.dg=colour;}else if(w->puna.attack){s.db=colour;s.dg=(colour>>1)+128;}else{s.dg=colour;s.db=(colour>>1)+128;}
 s.fade=3;s.fade_black=8;s.life=s.start_life=16;s.blend=2;s.dynamic=255;
 s.x=point[0]+(R()&31)-16;s.y=point[1]+(R()&31)-16;s.z=point[2]+(R()&31)-16;s.vx=((R()&511)-256)*4;s.vy=((R()&511)-256)*2;s.vz=((R()&511)-256)*4;
 if(shield){s.vx>>=1;s.vy>>=1;s.vz>>=1;}s.friction=4;s.flags=2;s.scalar=3;s.sw=s.width=(R()&1)+1;s.dw=(R()&3)+4;s.sh=s.height=(R()&1)+1;s.dh=(R()&3)+4;s.gravity=15;
#undef R
 if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
}
static void world_puna_summon_spark(Tr3Home *h){
 HomeWorld *w=h->level->home_world;Tr3Spark s={0};const int *v=w->puna.target;
#define R() tr3_nav_random(&w->control_random)
 s.on=1;s.sr=16;s.sg=64;s.dr=8;s.dg=32;s.fade=(R()&7)+16;s.fade_black=64;s.life=s.start_life=(R()&15)+96;s.blend=2;s.dynamic=255;
 s.x=v[0]+(R()&127)-64;s.y=v[1]-(R()&31);s.z=v[2]+(R()&127)-64;s.vx=(R()&255)-128;s.vy=-16-(R()&15);s.vz=(R()&255)-128;s.flags=0x30a;
 if(R()&1){s.flags|=16;s.rotation=R()&4095;int negative=R()&1,amount=(R()&7)+4;s.rotation_speed=negative?-amount:amount;}
 s.scalar=3;for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *p=h->level->sequences.data+8*i;if(tr3_u32(p)==296)s.sprite=(uint8_t)tr3_i16(p+6);}
 s.gravity=-8-(R()&7);s.max_y=-4-(R()&7);int size=(R()&31)+128;s.sw=s.width=size>>1;s.dw=size;size+=(R()&31)+32;s.sh=s.height=size>>1;s.dh=size;
#undef R
 if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
}
static void world_puna_shield_hit(Tr3Home *h,Tr3HomeItem *p,const int point[3]){
 HomeWorld *w=h->level->home_world;Tr3Tony *fx=&w->tony;int nearest=16,distance=INT32_MAX;
 for(int i=16;i<24;i++){Tr3TonyShield *v=fx->shield+i;int x=p->x+v->x-point[0],y=p->y+v->y-point[1],z=p->z+v->z-point[2],d=(int32_t)((uint32_t)x*x+(uint32_t)y*y+(uint32_t)z*z);if(d<distance){distance=d;nearest=i;}}
 const int power[]={0,144,200,144,192,192,224,224,200},offset[]={0,-1,1,-8,8};int strength=(unsigned)w->gun_type<9?power[w->gun_type]:0;
 for(int n=0;n<5;n++){int i=nearest+offset[n];if((i&7)==7 && offset[n]==-1)i+=8;if(!(i&7) && offset[n]==1)i-=8;Tr3TonyShield *v=fx->shield+i;uint32_t colour=0;
  for(int k=0;k<3;k++){int old=(v->colour>>(8*k))&255,limit=n?strength>>1:strength,value=strength>=200?limit:old+(strength>>(n?3:2));if(value>limit)value=limit;colour|=(uint32_t)value<<(8*k);}
  v->colour=colour;for(int k=0;k<3;k++){v->fade[k]=(tr3_nav_random(&w->control_random)&7)+8;if(w->gun_type==6 || w->gun_type==7)v->fade[k]>>=1;}
 }
 for(int n=0;n<7;n++)world_puna_spark(h,point,1);
}
Tr3Puna *tr3_home_puna_draw(Tr3Home *h,unsigned index){
 HomeWorld *w=h->level->home_world;if(!w || index>=w->count || w->items[index].object!=36)return NULL;Tr3Puna *b=&w->puna;Tr3HomeItem *p=w->items+index;
 b->beam_count=0;memset(b->lights,0,sizeof b->lights);tr3_puna_noise(b->noise,&w->draw_random);
 if(w->tony.explode)return b;
 int point[3];creature_point(h,p,b->attack?14:8,b->attack?0:8,b->attack?0:32,b->attack?0:b->charge && b->charge<64?136+4*b->charge:400,point);
 if(b->charge>=64 && b->charge<=128)memcpy(b->lights[2],point,12);
 if(!b->wobble && (b->attack?b->charge>=64 && b->charge<=96:b->charge>64)){
  if(b->attack && b->charge>90 && !b->lizard)world_puna_summon(h);
  int from[]={point[0],point[1],point[2],p->room},to[4],max=0;for(int k=0;k<3;k++){to[k]=b->target[k]-point[k];if(abs(to[k])>max)max=abs(to[k]);}
  int scale=max && max<20480?20480/max+1:1;for(int k=0;k<3;k++)to[k]=point[k]+to[k]*scale;to[3]=p->room;gun_clip(h,from,to);
  if(!b->attack && !h->burning){int bounds[6],lara[]={h->x,h->y,h->z};for(int k=0;k<6;k++)bounds[k]=tr3_home_frame_bound(h,k*2);if(tr3_puna_ray(from,to,lara,h->yaw,bounds)){h->health=0;h->burning=1;}}
  int count=abs(to[0]-from[0]);if(abs(to[2]-from[2])>count)count=abs(to[2]-from[2]);count=bounded(count>>8,8,24);
  int width=b->attack?3:7,angle=((uint16_t)p->yaw>>4)+1024,wx=tr3_visual_trig[(angle&4095)*2]>>width,wz=tr3_visual_trig[(angle&4095)*2+1]>>width;
  for(int layer=0;layer<2;layer++){
   world_puna_spark(h,to,0);int yoff[2]={0,0};b->beam_segments[layer]=count;b->beam_count++;
   for(int n=0;n<=count;n++){
    int xyz[3];for(int k=0;k<3;k++)xyz[k]=from[k]+((to[k]-from[k])/count)*n;
    if(n && n<count){int16_t *noise=b->noise[layer*4+n-1];for(int k=0;k<3;k++){int v=layer?-noise[k]:noise[k];xyz[k]+=k==1?v>>1:v;}for(int k=0;k<2;k++){yoff[k]+=(tr3_nav_random(&w->control_random)&31)-16;if(yoff[k]<-256)yoff[k]=-192;if(yoff[k]>256)yoff[k]=192;}}
    for(int side=0;side<2;side++){int *v=b->beam[layer][n][side];v[0]=xyz[0]+(n && n<count?(side?-wx:wx):0);v[1]=xyz[1]+(n && n<count?yoff[side]:0);v[2]=xyz[2]+(n && n<count?(side?-wz:wz):0);if(n==count)memcpy(v,to,12);}
   }
   for(int n=0;n<=count;n++)for(int side=0;side<2;side++){int c=n && n<count?(tr3_nav_random(&w->control_random)&255)>>layer:0;int green=c&248,blue=b->attack?((c>>4)&12)*8:c&248;b->beam_colour[layer][n][side]=(uint32_t)(((c&192)>>1)|(green<<8)|(blue<<16));}
   if(b->attack)for(int n=0;n<3;n++)world_puna_summon_spark(h);
  }
 }
 /* Authored staff chain and charging spokes, 47d5ab/47d926. */
 static const int nodes[5][3]={{120,68,136},{128,-64,136},{8,-120,136},{-128,-64,136},{-124,64,136}};
 int anchors[5][3];for(int i=0;i<5;i++)creature_point(h,p,8,nodes[i][0],nodes[i][1],nodes[i][2],anchors[i]);memcpy(b->lights[0],anchors[2],12);
 for(int layer=0;layer<2;layer++)for(int link=0;link<4+(!b->attack && b->charge && !b->wobble?5:0);link++){
  int id=b->beam_count++,charging=link>=4,first=charging?link-4:link;const int *from=anchors[first],*to=charging?point:anchors[first+1];b->beam_segments[id]=-4;
  for(int n=0;n<5;n++){int *v=b->beam[id][n][0],intensity=0,ni=charging?16+first*3+n-1:first*3+n-1;
   for(int k=0;k<3;k++){int noise=n && n<4 && (!charging || k<2)?b->noise[ni&31][k]>>(charging?4:3):0;v[k]=from[k]+(((to[k]-from[k])>>2)*n)+(layer?-noise:noise);}
   if(n==4)memcpy(v,to,12);if(n && n<4){intensity=0;for(int k=0;k<(charging?2:3);k++){int a=abs(b->noise[ni&31][k]);if(a>intensity)intensity=a;}if(intensity>255)intensity=511-intensity;if(intensity<0)intensity=0;}intensity>>=layer;intensity=intensity*((tr3_visual_trig[((w->tony.phase*16)&4095)*2]>>7)+64)>>6;
   b->beam_colour[id][n][0]=(uint32_t)((intensity<<8)|(intensity<<16));
  }
 }
 b->shield_hit=0;for(int i=8;i<32;i++){Tr3TonyShield *v=w->tony.shield+i;uint32_t colour=0;for(int k=0;k<3;k++){int value=((v->colour>>(8*k))&255)-v->fade[k];if(value<0)value=0;colour|=(uint32_t)value<<(8*k);}v->colour=colour;}
 return b;
}

const Tr3Puna *tr3_home_puna_state(const Tr3Home *h){const HomeWorld *w=h->level->home_world;return w?&w->puna:NULL;}
