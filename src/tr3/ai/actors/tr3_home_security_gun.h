#include "tr3_security_gun.h"
/* Owned security gun 4107a0. Alert bit is stored in item_flags[3] because
   Tr3HomeItem separates packed item flags from trigger flags. */
int tr3_home_security_barrel(const Tr3Home *h){const HomeWorld *w=h->level->home_world;return w?w->security_barrel:0;}
static void world_security_gun(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;Tr3HomeItem *p=w->items+index;
 if(p->age>1){p->age--;p->open=w->security_barrel=(tr3_nav_random(&w->control_random)&1)?4:5;int light[7];creature_point(h,p,2,p->open==4?110:-110,-30,-530,light);light[3]=p->age*2+8;light[4]=24;light[5]=16;light[6]=4;if(h->light_sink)h->light_sink(h->sound_user,light);}
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;if(p->status==3)p->status=1;
 if(p->hit)p->item_flags[3]|=0x4000;
 if(p->health<=0){p->item_flags[0]=0;world_explode_meshes(h,p,~0u,0);c->enabled=0;world_deactivate(w,p);p->status=2;p->flags|=0x100;return;}
 if(!(p->item_flags[3]&0x4000))return;
 Tr3HomeItem lara=creature_lara_item(h);lara.health=h->health;lara.speed=h->speed;lara.room=h->room;
 int move=h->motion_valid?h->motion_angle:h->yaw,dx=h->x-p->x+((14*h->speed*sine(move))>>14),dz=h->z-p->z+((14*h->speed*sine(move+16384))>>14),ax=abs(dx),az=abs(dz);
 int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),distance=ax>32000 || az>32000?INT32_MAX:dx*dx+dz*dz,dy=p->y-h->y;
 if(h->state==71 || h->state==72 || h->state==80 || h->state==81 || h->state==84 || h->state==85)dy-=384;
 int pitch=(int16_t)tr3_angle(ax>az?ax+(az>>1):az+(ax>>1),dy),targetable=mercenary_targetable(h,p,&lara,angle> -16384 && angle<16384,distance,1);
 Tr3SecurityGun decision={.state=p->state,.goal=p->goal,.latch=p->item_flags[0],.alert=1,.ai=c->ai,.targetable=targetable,.frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16),.angle=angle,.yaw=p->item_flags[1]};tr3_security_gun_decide(&decision);
 p->goal=decision.goal;p->item_flags[0]=decision.latch;if(!decision.alert)p->item_flags[3]&=~0x4000;p->item_flags[1]=decision.yaw;
 if(decision.fire){LondonGuardShot ctx={h,p,&lara,distance,(int16_t)(tr3_angle(dz,dx)-h->yaw+32768),targetable,10};london_guard_shot(&ctx,&w->control_random);p->age=10;world_sound(h,44,p->room,p->x,p->y,p->z,0);}
 coastal_joint_step(p->item_flags+2,-pitch);world_animate(h->level,p);
 if(angle>16384 || angle< -16384){p->yaw=(int16_t)(p->yaw+32768);if(angle)p->item_flags[1]=(int16_t)(p->item_flags[1]+32768);}
}
