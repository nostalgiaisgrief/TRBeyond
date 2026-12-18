#include "tr3_willard.h"
#include "../../effects/tr3_willard_particles.h"
static void willard_spark(Tr3Home *h,int hand,int slot,int node,int size,int vy){HomeWorld *w=h->level->home_world;int x=hand?w->items[slot].x:w->shells[slot].x,z=hand?w->items[slot].z:w->shells[slot].z;if(abs(h->x-x)>16384 || abs(h->z-z)>16384)return;Tr3Spark s;tr3_willard_spark(&s,&w->control_random,hand,slot,node,size,0,vy,0,tinnos_sprite(h->level));if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);}
static void willard_plasma_create(Tr3Home *h,const int *point,int room,int yaw,int type){HomeWorld *w=h->level->home_world;int id=tr3_effect_slot_create(&w->effects);if(id<0)return;Tr3GunShell *b=w->shells+id;memset(b,0,sizeof *b);w->effects.object[id]=b->object=369;b->x=point[0];b->y=point[1];b->z=point[2];b->room=room;b->yaw=yaw;b->speed=type==-16?0:(tr3_nav_random(&w->control_random)&31)+16;b->fall=-type*16;b->direction=type;}
static void world_willard_plasma(Tr3Home *h,int id){
 HomeWorld *w=h->level->home_world;Tr3GunShell *b=w->shells+id;int old[]={b->x,b->y,b->z};
 if(!b->direction){int a[2];gun_angles(h->x-b->x,h->y-b->y-256,h->z-b->z,a);b->yaw=a[0];b->pitch=a[1];if(b->speed<512)b->speed+=(b->speed>>4)+4;if((w->statistics.ticks*4)&4)willard_spark(h,0,id,0,b->speed>>1,0);}
 else{b->fall+=b->direction==1?1:2;if(!((w->statistics.ticks*4)&12)){if(b->speed)b->speed--;int vy=-(tr3_nav_random(&w->control_random)&31);willard_spark(h,0,id,0,-1-b->direction,vy);}}
 int horizontal=(b->speed*sine(b->pitch+16384))>>14;b->z+=(horizontal*sine(b->yaw+16384))>>14;b->x+=(horizontal*sine(b->yaw))>>14;b->y+=b->fall-((b->speed*sine(b->pitch))>>14);int room=b->room;Sector s=creature_sector(h,&room,b->x,b->y,b->z);
 int impact=b->y>=s.floor || b->y<s.ceiling,dx=b->x-h->x,dy=b->y-h->y,dz=b->z-h->z;int hit=!impact && !b->direction && abs(dx)<=200 && abs(dz)<=200 && abs(dy)<=3072 && dx*dx+dz*dz<=40000 && dy>=tr3_home_frame_bound(h,4) && dy<=tr3_home_frame_bound(h,6)+100;
 if(hit){for(int j=14;j>=0;j-=2){int point[3];bullet_lara_point(h,j,point);int yaw=tr3_nav_random(&w->control_random)*2;willard_plasma_create(h,point,b->room,yaw,1);}if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_LARA_GREEN_BURN,1,&w->control_random);h->health=-1;}
 if(impact && !b->direction){int n=(tr3_nav_random(&w->control_random)&3)+2;for(int j=0;j<n;j++){int yaw=b->yaw+(tr3_nav_random(&w->control_random)&16383)+24576;willard_plasma_create(h,old,b->room,yaw,1);}}
 if(impact || hit){if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_GAS_REMOVE,id,&w->control_random);tr3_effect_slot_kill(&w->effects,id);return;}
 if(room!=b->room)b->room=h->room;int r=tr3_nav_random(&w->control_random),light[]={b->x,b->y,b->z,b->direction?7:13,r&7,31-((r>>4)&3),24-((r>>6)&3)};if(h->light_sink)h->light_sink(h->sound_user,light);
}
static int willard_nearest(Tr3HomeItem **points,int count,int x,int z,int last,int *distance){int best=-1;*distance=INT32_MAX;for(int k=0;k<(last<0?count:3);k++){int i=last<0?k:(last+k+count-1)%count,dx=(points[i]->x-x)>>6,dz=(points[i]->z-z)>>6,d=dx*dx+dz*dz;if(d<*distance){*distance=d;best=i;}}return best;}
static void willard_shield(Tr3Home *h,Tr3HomeItem *p){
 (void)p;HomeWorld *w=h->level->home_world;Tr3Tony *b=&w->tony;int count=b->explode;const int radius[]={1600,5600,6400,5600,1600},end[]={-7680,-4224,-768,2688,6144},start[]={-1536,-1152,-768,-384,0};
 for(int i=0;i<5;i++)if(count<128){b->radius[i]=(radius[i]*count>>7)+(radius[i]>>4);b->height[i]=start[i]+((end[i]-start[i])*count>>7);}
 for(int row=0;row<5;row++)for(int j=0;j<8;j++){Tr3TonyShield *v=b->shield+8*row+j;int angle=((b->phase&63)*8+j*512)&4095;v->x=(int16_t)(tr3_visual_trig[angle*2]*b->radius[row]>>11);v->y=b->height[row];v->z=(int16_t)(tr3_visual_trig[angle*2+1]*b->radius[row]>>11);if(row && row!=4 && count<64){int g=(tr3_nav_random(&w->draw_random)&31)+224,blue=(tr3_nav_random(&w->draw_random)&63)+(g>>1),r=tr3_nav_random(&w->draw_random)&63,scale=64-count;v->colour=(r*scale>>6)|((g*scale>>6)<<8)|((blue*scale>>6)<<16);}else v->colour=0;}
}
static void world_willard(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c || (!c->enabled && !creature_enable_jungle(h,c,0)))return;Tr3HomeItem *p=w->items+index;const uint8_t *m=tr3_model(h->level,49);if(!m)return;p->status=1;
 Tr3HomeItem *path[16],*node[4];int np=0,nn=0;for(unsigned i=w->count;i-->0;){Tr3HomeItem *q=w->items+i;if(q->object==80 && np<16)path[np++]=q;if(q->object==81 && nn<4)node[nn++]=q;}if(np!=16 || nn!=4)return;
 int d,ld,nd;p->open=willard_nearest(path,16,p->x,p->z,p->open,&d);p->other_room=willard_nearest(path,16,h->x,h->z,p->other_room,&ld);int ni=willard_nearest(node,4,h->x,h->z,-1,&nd),off=nd<ld || p->y>h->y+2048;
 int ndx=node[ni]->x-p->x,ndz=node[ni]->z-p->z,node_distance=(int32_t)((uint32_t)ndx*ndx+(uint32_t)ndz*ndz);
 Tr3Tony *b=&w->tony;int artifacts=0;for(int i=0;i<4;i++)artifacts+=(b->artefact>>i)&1;
 const uint8_t *an=h->level->animations.data+32*p->animation;int first=tr3_i16(an+16),last=tr3_i16(an+18),alive=h->health>0;
 if(p->health<=0 && artifacts==4 && p->item_flags[1]){
  if(p->state!=4){p->animation=tr3_u16(m+16)+7;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=4;}
  else if(p->frame>=last-2){p->frame=last-2;p->visual_active=1;
   if(!b->explode){b->rings=0;for(int i=0;i<6;i++){Tr3TonyRing *r=b->ring+i;r->on=0;r->life=32;r->speed=128+32*i;r->radius=512;r->xrot=((tr3_nav_random(&w->control_random)&511)-256)&4095;r->zrot=((tr3_nav_random(&w->control_random)&511)-256)&4095;}}
   if(b->explode<256)b->explode++;
   if(b->explode>128 && b->rings==6 && !b->ring[5].on){p->health=-16384;p->flags|=0x100;p->status=2;world_deactivate(w,p);c->enabled=0;b->dead=1;return;}
   /* Willard's rings share Tony's saved pool; his burst includes joint fragments. */
   int count=b->explode;if(count==1 || count==15 || count==25 || count==35 || count==45 || count==55){int x=p->x+(tr3_nav_random(&w->draw_random)&1023)-512,y=p->y-(tr3_nav_random(&w->draw_random)&1023)-256,z=p->z+(tr3_nav_random(&w->draw_random)&1023)-512;Tr3TonyRing *r=b->ring+b->rings++;r->x=x;r->y=y;r->z=z;r->on=1;for(int j=0;j<24;j+=3){int point[3];creature_point(h,p,j,0,0,0,point);int yaw=tr3_nav_random(&w->control_random)*2;willard_plasma_create(h,point,p->room,yaw,4);}tr3_home_explosion(h,24,y,z,3,-2,2,0);world_sound(h,76,p->room,p->x,p->y,p->z,0x800004);}
   willard_shield(h,p);return;
  }
 }else{
  if(p->health>0){int delta=(int16_t)(p->other_room-p->open);if(p->item_flags[0]==-1 && ((delta<0 && delta> -6) || delta>10))p->item_flags[2]=1;else if(p->item_flags[0]==1 && ((delta>0 && delta<6) || delta< -10))p->item_flags[2]=-1;}
  Tr3HomeItem *q=path[p->open];if(p->health>0){c->target[0]=q->x+((sine(q->yaw)*p->item_flags[0]*1024)>>14);c->target[2]=q->z+((sine(q->yaw+16384)*p->item_flags[0]*1024)>>14);}
  int move=h->motion_valid?h->motion_angle:h->yaw,dx=creature_ai_delta(h->x-p->x,h->speed,move,p->yaw,50),dz=creature_ai_delta(h->z-p->z,h->speed,move+16384,p->yaw+16384,50),angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384,distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
  Tr3Willard s={.state=p->state,.goal=p->goal,.health=p->health,.flags=c->flags,.max_turn=c->max_turn,.frame=p->frame-first,.artifacts=artifacts,.vulnerable=p->item_flags[1],.timer=p->age,.direction=p->item_flags[0],.wanted=p->item_flags[2],.off_path=off,.node_distance=node_distance,.distance=distance,.ahead=ahead,.bite=creature_bite(ahead,h->health,p->y,h->y),.lara_alive=alive,.touch=p->touch,.random=w->control_random};tr3_willard_decide(&s);p->goal=s.goal;p->health=s.health;c->flags=s.flags;c->max_turn=s.max_turn;p->age=s.timer;p->item_flags[1]=s.vulnerable;p->item_flags[0]=s.direction;w->control_random=s.random;if(s.turnaround)p->yaw=(int16_t)(p->yaw+32768);
  if(s.damage){h->health=(int16_t)(h->health-s.damage);if(s.damage>10)h->hit=1;}if(s.blood&1)creature_blood(h,p,20,19,-13,3);if(s.blood&2)creature_blood(h,p,23,19,-13,3);
  if(p->state==2 || p->state==10){c->target[0]=h->x;c->target[2]=h->z;}
  if(s.shoot)for(int side=0;side<2;side++){int point[3];creature_point(h,p,side?23:20,side?64:-64,410,0,point);willard_plasma_create(h,point,p->room,p->yaw+(side?4096:-4096),0);}
  if(p->state==10 && p->health>0){int amount=p->frame-first;if(amount>16){amount=last-p->frame;if(amount>16)amount=16;}int r=tr3_nav_random(&w->control_random),light[7];creature_point(h,p,17,0,0,0,light);light[3]=12;light[4]=((r&7)*amount)>>4;light[5]=((31-((r>>4)&3))*amount)>>4;light[6]=((24-((r>>6)&3))*amount)>>4;if(h->light_sink)h->light_sink(h->sound_user,light);willard_spark(h,1,index,7,amount*4,0);willard_spark(h,1,index,8,amount*4,0);}
  if(alive && h->health<=0){p->animation=tr3_u16(m+16)+6;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=3;const uint8_t *extra=tr3_model(h->level,13);if(extra){set_anim(h,tr3_u16(extra+16),-1);h->state=0;h->goal=2;h->x=p->x;h->y=p->y;h->z=p->z;h->yaw=p->yaw;h->pitch=p->pitch;h->roll=p->roll;h->room=p->room;h->speed=h->fall=h->gravity=0;advance(h);h->health=h->air=-1;h->hands_busy=1;w->shiva_lara_extra=1;w->pistols.status=1;w->gun_type=0;}c->max_turn=0;return;}
 }
 p->box=creature_box(h->level,p->room,p->x,p->z);int turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);creature_move(h,c,turn);
}
