#include "tr3_sophia.h"
/* Sophia's extra rotations occupy otherwise unused fields; the four original
   item flags remain intact for proximity, light phase, electrocution and route. */
static void sophia_fire(Tr3Home *h,Tr3HomeItem *actor,const int point[3],int type,int yaw){
 HomeWorld *w=h->level->home_world;unsigned n=h->level->items.count;
 while(n<w->count && w->items[n].status!=3)n++;if(n==w->count){if(n>=world_capacity(h->level))return;w->count++;}
 Tr3HomeItem *p=w->items+n;memset(p,0,sizeof *p);p->object=371;p->room=actor->room;p->other_room=p->linked_room=-1;p->x=point[0];p->y=point[1];p->z=point[2];
 const uint8_t *m=tr3_model(h->level,371);p->animation=m?tr3_u16(m+16):0;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);
 if(type==2){p->y+=actor->y-384;p->pitch=(int16_t)(-point[1]*32);p->yaw=(int16_t)(tr3_nav_random(&w->control_random)*2);p->item_flags[2]=1;}
 else{int angles[2];gun_angles(h->x-point[0],h->y-point[1]-256,h->z-point[2],angles);p->pitch=(int16_t)angles[1];p->yaw=(int16_t)yaw;}
 p->speed=type==1?24:16;p->item_flags[0]=type==1?31:-24;p->item_flags[1]=type==1?16:4;world_activate(w,p);world_link_room(w,p);
}
static void sophia_fragment(Tr3Home *h,const int point[3],int room,int yaw,int harmless){
 HomeWorld *w=h->level->home_world;int speed=64+(tr3_nav_random(&w->control_random)&31),angle=(int16_t)(yaw+tr3_nav_random(&w->control_random)+16384);
 int n=tr3_effect_slot_create(&w->effects);if(n<0)return;Tr3GunShell *b=w->shells+n;memset(b,0,sizeof *b);w->shell_alive[n]=0;w->effects.object[n]=b->object=372;b->x=point[0];b->y=point[1];b->z=point[2];b->pitch=8192;b->yaw=angle;b->speed=speed;b->room=room;b->direction=1;b->pad=harmless;
}
static int sophia_near_lara(Tr3Home *h,int x,int y,int z,int radius){
 int dx=x-h->x,dz=z-h->z,dy=y-h->y;
 return abs(dx)<=radius && abs(dz)<=radius && abs(dy)<=3072 && dx*dx+dz*dz<=radius*radius && dy>=frame_bound(h,4) && dy<=frame_bound(h,6)+100;
}
static void sophia_fragment_spark(Tr3Home *h,int index,int vy){
 HomeWorld *w=h->level->home_world;Tr3GunShell *b=w->shells+index;if(abs(h->x-b->x)>16384 || abs(h->z-b->z)>16384)return;Tr3Spark s={0};
#define R() tr3_nav_random(&w->control_random)
 s.on=1;s.sg=255;s.sb=48+(R()&31);s.sr=48;s.dg=192+(R()&63);s.dr=32;s.db=128+(R()&63);s.fade=12+(R()&3);s.fade_black=8;s.life=s.start_life=24+(R()&7);s.blend=2;s.dynamic=255;
 s.x=(R()&15)-8;s.z=(R()&15)-8;s.vx=(R()&255)-128;s.vy=vy;s.vz=(R()&255)-128;s.friction=5;s.flags=0x24a;
 if(R()&1){s.flags=0x25a;s.rotation=R()&4095;int negative=R()&1,amount=(R()&15)+16;s.rotation_speed=negative?-amount:amount;}
 s.fx=(uint8_t)index;s.scalar=1;for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *q=h->level->sequences.data+8*i;if(tr3_u32(q)==296)s.sprite=(uint8_t)tr3_u16(q+6);}
 s.sw=s.sh=s.width=s.height=(R()&31)+64;s.dw=s.dh=s.width>>2;gun_spark(h,&s);
#undef R
}
static void world_sophia_bolt(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;int old[]={p->x,p->y,p->z},room=p->room;
 int speed=(p->speed*sine(p->pitch+16384))>>14;p->z+=(speed*sine(p->yaw+16384))>>14;p->x+=(speed*sine(p->yaw))>>14;p->y-=(p->speed*sine(p->pitch))>>14;
 if(p->speed<384)p->speed=(int16_t)(p->speed+(p->speed>>3)+2);
 if(p->item_flags[2] && p->speed>192 && ++p->item_flags[3]>=16){harpoon_kill(w,p);return;}
 Sector s=creature_sector(h,&room,p->x,p->y,p->z);p->room=room;world_link_room(w,p);
 if(!p->item_flags[2]){
  int hit=sophia_near_lara(h,p->x,p->y,p->z,400);p->floor=s.floor;
  if(hit || p->y>=s.floor || p->y<=s.ceiling){
   int strong=p->item_flags[0]>=0,count=2+strong;world_sound(h,105,p->room,p->x,p->y,p->z,0);
   tr3_home_explosion(h,old[0],old[1],old[2],count,-2,2,p->room);
   for(int i=0;i<count;i++)tr3_home_explosion(h,old[0],old[1],old[2],2,-1,2,p->room);
   for(int i=0;i<count+1;i++)sophia_fragment(h,old,room,p->yaw,0);
   if(hit){h->health=(int16_t)(h->health-30-512*strong);h->hit=1;}
   else{int dx=h->x-p->x,dy=h->y-p->y-256,dz=h->z-p->z;unsigned d=(unsigned)dx*dx+(unsigned)dy*dy+(unsigned)dz*dz;int distance=(int)sqrt((double)d);if(distance<1024){h->health=(int16_t)(h->health-((1024-distance)>>(strong?4:6)));h->hit=1;}}
   harpoon_kill(w,p);return;
  }
 }
 int green=31-(tr3_nav_random(&w->control_random)&7),blue=green>>1,radius=abs(p->item_flags[0]);
 if(p->item_flags[0]<0){if(p->item_flags[2]){green=green*(16-p->item_flags[3])>>4;blue=blue*(16-p->item_flags[3])>>4;}if(radius>10){p->item_flags[0]++;p->item_flags[1]+=2;}}
 else if(radius>16){p->item_flags[0]--;p->item_flags[1]+=4;}
 int light[]={p->x,p->y,p->z,radius,0,green,blue};if(h->light_sink)h->light_sink(h->sound_user,light);
}
static void world_sophia_fragment(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;Tr3GunShell *b=w->shells+index;b->frame=(int16_t)(b->frame+1);if(b->speed>8)b->speed-=2;if(b->pitch> -15360)b->pitch-=256;
 int old_y=b->y,speed=b->speed*sine(b->pitch+16384)>>14;b->z+=speed*sine(b->yaw+16384)>>14;b->x+=speed*sine(b->yaw)>>14;b->y+=b->frame-(b->speed*sine(b->pitch)>>14);
 if(!(w->tony.phase&15))sophia_fragment_spark(h,index,abs(old_y-b->y)*8);
 int room=b->room;Sector s=creature_sector(h,&room,b->x,b->y,b->z);
 if(b->y>=s.floor || b->y<s.ceiling || (h->level->rooms[room].flags&1)){if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_GAS_REMOVE,index,&w->control_random);tr3_effect_slot_kill(&w->effects,index);return;}
 if(!b->pad && sophia_near_lara(h,b->x,b->y,b->z,200)){h->health=(int16_t)(h->health-25);h->hit=1;if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_GAS_REMOVE,index,&w->control_random);tr3_effect_slot_kill(&w->effects,index);return;}
 /* 45201e uses Lara's room when the fragment crosses a portal. */
 if(room!=b->room)b->room=h->room;
 int random=tr3_nav_random(&w->control_random),light[]={b->x,b->y,b->z,b->direction?7:13,random&7,31-((random>>4)&3),24-((random>>6)&3)};if(h->light_sink)h->light_sink(h->sound_user,light);
}
static void world_sophia_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c || (!c->enabled && !creature_enable_jungle(h,c,0)))return;
 Tr3HomeItem *p=w->items+index;Tr3Tony *b=&w->tony;const uint8_t *model=tr3_model(h->level,57);if(!model)return;p->status=1;int base=tr3_u16(model+16),turn=0,head=0,torso=0,pitch=0,tilt=0;
 if(p->item_flags[2]){int n=p->item_flags[2],light[]={p->x,p->y,p->z,0,0,0,0};if(n==1)p->health=0;
  if(n>=12){light[6]=16+(tr3_nav_random(&w->control_random)&7);light[5]=8+(tr3_nav_random(&w->control_random)&7);light[3]=8+(tr3_nav_random(&w->control_random)&3);}
  else{light[6]=31;light[5]=32-n;light[4]=(tr3_nav_random(&w->control_random)&7)-n+16;light[3]=25-2*n+(tr3_nav_random(&w->control_random)&1);}if(h->light_sink)h->light_sink(h->sound_user,light);
 }
 int points[3][3];const int local[3][3]={{16,56,356},{-28,48,304},{-72,48,356}};for(int i=0;i<3;i++)creature_point(h,p,10,local[i][0],local[i][1],local[i][2],points[i]);
 if(p->health<=0){
  if(p->state!=6){p->animation=base+17;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=6;}
  int end=tr3_i16(h->level->animations.data+32*p->animation+18);
  if(end-p->frame==1){p->visual_active=1;
   if(!b->explode){b->rings=0;for(int i=0;i<6;i++){Tr3TonyRing *r=b->ring+i;r->on=0;r->life=32;r->radius=512;r->speed=128+32*i;r->xrot=((tr3_nav_random(&w->control_random)&511)-256)&4095;r->zrot=((tr3_nav_random(&w->control_random)&511)-256)&4095;}
    if(!b->dropped){monkey_drop(h,c);if(c->carried<0)for(unsigned i=0;i<w->count;i++)if(w->items[i].object==242 && w->items[i].room==p->room)world_activate(w,w->items+i);b->dropped=1;}
   }
   if(b->explode<256)b->explode++;
   if(b->explode>128 && b->rings==6 && !b->ring[5].on){p->health=-16384;p->flags|=0x100;p->status=2;p->room=255;world_deactivate(w,p);world_link_room(w,p);c->enabled=0;b->dead=1;return;}
   world_tony_burst(h,p);return;
  }
 }else{
  p->box=creature_box(h->level,p->room,p->x,p->z);if(c->ai)monkey_target(h,c);
  Tr3HomeItem lara=creature_lara_item(h);lara.health=h->health;lara.speed=h->speed;lara.room=h->room;Tr3HomeItem *q=c->enemy>=0?w->items+c->enemy:&lara;
  int move=q==&lara && h->motion_valid?h->motion_angle:q->yaw,dx=creature_ai_delta(q->x-p->x,q->speed,move,p->yaw,50),dz=creature_ai_delta(q->z-p->z,q->speed,move+16384,p->yaw+16384,50),dy=p->y-q->y;
  int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384,distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
  if(q==&lara && (h->state==71 || h->state==72 || h->state==80 || h->state==81 || h->state==84 || h->state==85))dy-=384;
  int ax=abs(dx),az=abs(dz),aim_pitch=(int16_t)tr3_angle(ax>az?ax+(az>>1):az+(ax>>1),dy);
  int lx=h->x-p->x,lz=h->z-p->z,ld=q==&lara?distance:(int32_t)((uint32_t)lx*lx+(uint32_t)lz*lz),la=q==&lara?angle:(int16_t)(tr3_angle(lz,lx)-p->yaw);
  if(q!=&lara){ax=abs(lx);az=abs(lz);aim_pitch=(int16_t)tr3_angle(ax>az?ax+(az>>1):az+(ax>>1),p->y-h->y);}
  int eb=creature_box(h->level,q->room,q->x,q->z),zone=tr3_nav_zone(h->level,&c->lot,w->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,w->flipped,eb);
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={q->x,q->y,q->z,q->yaw,eb,q->health,q->hit};tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,&e,&c->mood,zone,ez,&w->control_random,c->target,0,1,c->alerted,distance,0);
  turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
  if(p->hit || ld<0x100000 || london_lara_visible(h,p,la,ld) || h->y<p->y)creature_alert_same_type(w,p->object);if(h->y<p->y)c->hurt=1;
  if(p->timer>0)p->timer--;p->health=300;
  Tr3Sophia d={.state=p->state,.goal=p->goal,.required=p->required,.flags=c->flags,.max_turn=c->max_turn,.mood=c->mood,.ai=c->ai,.reached=c->reached,.alerted=c->alerted,.ahead=ahead,.bite=creature_bite(ahead,q->health,p->y,q->y),.distance=distance,.lara_distance=ld,.lara_angle=la,.angle=angle,.turn=turn,.y=p->y,.lara_y=h->y,.timer=p->timer,.charged=w->sophia.charged,.yaw=p->yaw,.route=p->item_flags[3],.random=w->control_random};
  tr3_sophia_decide(&d);p->goal=d.goal;p->required=d.required;p->yaw=d.yaw;p->item_flags[3]=d.route;c->flags=d.flags;c->max_turn=d.max_turn;c->ai=d.ai;c->reached=d.reached;head=d.head;tilt=d.tilt;w->control_random=d.random;
  if(p->state==4 || p->state==5 || p->state==7 || p->state==8){
   if(c->reached){c->reached=0;c->ai=(c->ai&~29)|2;p->item_flags[3]=(int16_t)(p->item_flags[3]+8192);}
   p->yaw=(int16_t)(p->yaw+bounded(la,-728,728));c->max_turn=0;
   const uint8_t *an=h->level->animations.data+32*p->animation;int relative=p->frame-tr3_i16(an+16);
   if(p->state==4){head=la;
    if(p->animation==base+1){if(!relative)p->timer=600;else if(p->hit && p->goal!=1){world_sound_stop(h,352);world_sound(h,353,p->room,p->x,p->y,p->z,0);world_sound(h,355,p->room,p->x,p->y,p->z,0);p->goal=1;}}
    else if(p->animation==base+2 && p->frame==tr3_i16(an+18))w->sophia.charged=1;
    if(!(b->phase&7)){int pt[]={p->x,(tr3_nav_random(&w->control_random)&511)-256,p->z};sophia_fire(h,p,pt,2,0);
     for(int i=0;i<6;i++){Tr3TonyRing *r=b->ring+i;if(r->on)continue;r->on=1;r->life=64;r->speed=(tr3_nav_random(&w->control_random)&15)+16;r->x=p->x;int off=tr3_nav_random(&w->control_random)&1023;r->y=p->y-off+128;r->z=p->z;r->xrot=((tr3_nav_random(&w->control_random)&511)-256)&4095;r->zrot=((tr3_nav_random(&w->control_random)&511)-256)&4095;r->radius=2048-abs(off-512);break;}
    }
   }else{torso=la;pitch=aim_pitch;if(p->state!=8)w->sophia.charged=0;if(relative==(p->state==8?14:36)){sophia_fire(h,p,points[0],0,p->yaw+512);if(p->state!=8)sophia_fire(h,p,points[1],1,p->yaw);sophia_fire(h,p,points[2],0,p->yaw-512);}}
  }
 }
 int roll=(int16_t)(tilt*4-p->roll);p->roll=(int16_t)(p->roll+bounded(roll,-546,546));coastal_joint_step(&p->age,torso);coastal_joint_step(&p->open,pitch);coastal_joint_step(&c->head,head);
 if(p->state!=6 && (p->state<9 || p->state>12)){
  int x=p->x>>10,z=p->z>>10,y=p->y,room=p->room;creature_move(h,c,turn);int vault=p->floor>y+896?-4:p->y>y-384?0:p->y>y-640?2:p->y>y-896?3:4;
  if(vault){int nx=p->x>>10,nz=p->z>>10;if(z==nz){if(x==nx)vault=0;else if(x<nx){p->yaw=16384;p->x=(nx<<10)-96;}else{p->yaw=-16384;p->x=(x<<10)+96;}}else if(x==nx){if(z<nz){p->yaw=0;p->z=(nz<<10)-96;}else{p->yaw=-32768;p->z=(z<<10)+96;}}
   if(vault){p->floor=p->y=y;p->room=room;world_link_room(w,p);c->max_turn=0;p->animation=base+(vault==-4?21:vault==2?9:vault==3?18:15);p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=vault==-4?12:vault==2?9:vault==3?10:11;}
  }
 }else{c->max_turn=0;creature_move(h,c,turn);}
 int green=abs(tr3_visual_trig[p->item_flags[1]*128]>>7)+(tr3_nav_random(&w->control_random)&7);if(green>31)green=31;green>>=1;int light[]={points[1][0],points[1][1],points[1][2],10,0,green,green>>1};if(h->light_sink)h->light_sink(h->sound_user,light);p->item_flags[1]=(p->item_flags[1]+1)&63;
 if(p->health>0 && p->item_flags[0]!=2 && h->health>0){int dx=h->x-p->x,dy=h->y-p->y-256,dz=h->z-p->z;if(abs(dx)<=8000 && abs(dy)<=8000 && abs(dz)<=8000 && (int)sqrt((double)dx*dx+(double)dy*dy+(double)dz*dz)<2816){p->item_flags[0]=2;for(int i=0;i<3;i++){Tr3TonyRing *r=w->sophia.proximity+i;r->on=1;r->life=32;r->speed=(i==1?5:4)*16;r->radius=(i==1?3:2)*256;r->x=p->x;r->y=p->y-512+128*i;r->z=p->z;r->xrot=r->zrot=0;}}}
 else if(!w->sophia.proximity[0].on && !w->sophia.proximity[1].on && !w->sophia.proximity[2].on)p->item_flags[0]=0;
}
/* DrawLondonBoss 451640 owns ring updates and collision, as in the original.
   Charge and death rings share the original six-slot pool. */
static void sophia_ring_vertices(HomeWorld *w,Tr3TonyRing *r,int charge){
 int shade=charge?(r->life>32?(64-r->life)*2:r->life<8?r->life*8:64):(r->life>24?(32-r->life)*4:r->life<16?r->life*2:32);
 for(int k=0;k<16;k++){int rad=k<8?r->radius:r->radius>>1,angle=((w->tony.phase&63)*8+(k&7)*512)&4095;int16_t pos[]={(int16_t)(tr3_visual_trig[angle*2]*rad>>12),(int16_t)(tr3_visual_trig[angle*2+1]*rad>>12)};memcpy(r->vertices+8*k,pos,4);uint32_t colour=0;
  if(!charge || k<8){int green=(tr3_nav_random(&w->draw_random)&31)+224,blue=(tr3_nav_random(&w->draw_random)&63)+(green>>2),red=tr3_nav_random(&w->draw_random)&63;int scale=charge?shade:k<8?shade:shade>>1,shift=charge?7:5;colour=(red*scale>>shift)|((green*scale>>shift)<<8)|((blue*scale>>shift)<<16);}
  memcpy(r->vertices+8*k+4,&colour,4);
 }
}
const Tr3TonyRing *tr3_home_sophia_rings(Tr3Home *h,int charge){
 HomeWorld *w=h->level->home_world;Tr3TonyRing *rings=charge?w->tony.ring:w->sophia.proximity;
 if(!charge && rings[1].speed>=0){Tr3TonyRing *r=rings+1;int dx=h->x-r->x,dz=h->z-r->z,distance=abs(dx)>16000 || abs(dz)>16000?32767:dx*dx+dz*dz;
  if(distance<r->radius*r->radius){h->health=(int16_t)(h->health-200);h->hit=1;int yaw=(int16_t)tr3_angle(dz,dx);if(abs((int16_t)(h->yaw-yaw))<16384){h->speed=75;h->yaw=yaw;}else{h->speed=-75;h->yaw=(int16_t)(yaw-32768);}h->gravity=1;h->fall=-50;h->roll=h->pitch=0;set_anim(h,34,-1);h->state=h->goal=3;
   tr3_home_explosion(h,h->x,h->y,h->z,3,-2,2,h->room);int point[]={h->x,h->y,h->z};for(int i=0;i<3;i++){int angle=tr3_nav_random(&w->control_random)*2;sophia_fragment(h,point,h->room,angle,1);}for(int i=0;i<3;i++)rings[i].speed=(int16_t)((-rings[i].speed)>>2);
  }
 }
 for(int i=0;i<(charge?6:3);i++){Tr3TonyRing *r=rings+i;if(!r->on)continue;r->life--;if(!charge && !r->life){r->on=0;continue;}r->radius=(int16_t)(r->radius+(charge?-r->speed:r->speed));
  if(!r->life || (charge && r->radius<=0)){r->on=0;continue;}r->speed=(int16_t)(r->speed+(charge?2:r->speed<0?-1:i==1?3:2));sophia_ring_vertices(w,r,charge);
 }
 return rings;
}
int tr3_home_sophia_electric(Tr3Home *h,int layer,int points[62][3],int colour[62]){
 HomeWorld *w=h->level->home_world;if(!layer)tr3_puna_noise(w->puna.noise,&w->draw_random);
 static const int joint[][2]={{0,1},{1,2},{2,3},{0,4},{4,5},{5,6},{0,7},{7,8},{8,9},{9,10},{7,11},{11,12},{12,13},{7,14}};
 static const int ends[]={0,0,1,0,0,1,1,0,0,1,0,0,1,1};int count=0,sign=layer?-1:1;
 /* 478600 deliberately obtains Lara's joints, even when called by Sophia. */
 Tr3HomeItem lara=creature_lara_item(h);
 for(int i=0;i<14;i++){int from[3],to[3],off=ends[i] && i!=13?0:sign*48;creature_point(h,&lara,joint[i][0],sign*48,0,sign*48,from);creature_point(h,&lara,joint[i][1],off,i==13?-64:0,off,to);
  for(int n=0;n<(ends[i]?5:4);n++){int intensity=0;for(int k=0;k<3;k++){int noise=n && n<4?w->puna.noise[(((i*5)&15)+n-1)&31][k]:0;points[count][k]=from[k]+(((to[k]-from[k])>>2)*n)+sign*(noise>>3);if(abs(noise)>intensity)intensity=abs(noise);}if(n==4)memcpy(points[count],to,12);if(intensity>255)intensity=511-intensity;if(intensity<0)intensity=0;colour[count++]=intensity>>layer;}
 }
 return count;
}
int tr3_home_sophia_bolt_mesh(const Tr3HomeItem *p,int points[18][3],int shades[6]){
 int charge=p->item_flags[2]!=0,width=p->item_flags[1]>>(charge?1:0),velocity[3],speed=p->speed*sine(p->pitch+16384)>>14;
 velocity[0]=speed*sine(p->yaw)>>14;velocity[1]=-(p->speed*sine(p->pitch)>>14);velocity[2]=speed*sine(p->yaw+16384)>>14;
 HomeJoint m=gun_view(p->yaw,p->pitch);int corners[4][3];const int signs[4][2]={{-1,-1},{1,-1},{1,1},{-1,1}};
 for(int i=0;i<4;i++)for(int k=0;k<3;k++)corners[i][k]=(m.r[0][k]*signs[i][0]*width+m.r[1][k]*signs[i][1]*width)>>14;
 points[0][0]=p->x;points[0][1]=p->y;points[0][2]=p->z;int centre[]={p->x,p->y,p->z};
 for(int ring=0;ring<(charge?1:4);ring++)for(int i=0;i<4;i++)for(int k=0;k<3;k++){int offset=corners[i][k];points[1+ring*4+i][k]=centre[k]+offset-(offset>>2)*ring-velocity[k]*(ring+2);}
 int end=charge?5:17;for(int k=0;k<3;k++)points[end][k]=centre[k]-velocity[k]*(charge?5:6);
 for(int i=0;i<(charge?3:6);i++){int value=i==0?128:i==(charge?2:5)?0:80-16*i;shades[i]=charge?value*(16-p->item_flags[3])>>4:value;}
 return charge?2:5;
}
