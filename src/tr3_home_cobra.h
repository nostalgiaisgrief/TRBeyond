/* CobraControl 41d290; thresholds below level 9 (Temple/River/Caves). */
typedef struct {int state,goal,health,stored,flags,yaw,angle,distance,bite,enemy_health,enemy_speed,hit,touch,damage,death;} Tr3Cobra;
static void tr3_cobra_decide(Tr3Cobra *c){
 c->damage=c->death=0;
 if(c->health<=0 && c->health!=-16384){c->death=c->state!=4;return;}
 int angle=(int16_t)(c->angle+3072);c->yaw=(int16_t)(c->yaw+(angle>1820?1820:angle< -1820?-1820:angle));
 switch(c->state){
 case 1:c->flags=0;if(c->distance>9437184)c->goal=3;else if(c->enemy_health>0 && ((c->bite && c->distance<1048576) || c->hit || c->enemy_speed>15))c->goal=2;break;
 case 0:c->health=c->stored;break;
 case 2:if(c->flags!=1 && (c->touch&0x2000)){c->flags=1;c->damage=80;}break;
 case 3:c->flags=0;if(c->health!=-16384){c->stored=c->health;c->health=-16384;}if(c->distance<2359296 && c->enemy_health>0){c->goal=0;c->health=c->stored;}break;
 }
}
static void world_cobra_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c || (!c->enabled && !creature_enable_jungle(h,c,0)))return;
 Tr3HomeItem *p=w->items+index;const uint8_t *m=tr3_model(h->level,69);if(!m)return;p->status=1;
 int move=h->motion_valid?h->motion_angle:h->yaw;
 int dx=h->x-p->x+((14*h->speed*sine(move))>>14),dz=h->z-p->z+((14*h->speed*sine(move+16384))>>14);
 int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),turn=0;
 if(p->health>0 || p->health==-16384){c->target[0]=h->x;c->target[2]=h->z;turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);}
 Tr3Cobra a={.state=p->state,.goal=p->goal,.health=p->health,.stored=p->item_flags[2],.flags=c->flags,.yaw=p->yaw,.angle=angle,.distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz,.bite=angle> -16384 && angle<16384,.enemy_health=h->health,.enemy_speed=h->speed,.hit=p->hit,.touch=p->touch};
 tr3_cobra_decide(&a);p->goal=a.goal;p->health=a.health;p->item_flags[2]=a.stored;c->flags=a.flags;p->yaw=a.yaw;
 if(a.death){p->animation=tr3_u16(m+16)+4;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=4;}
 if(a.damage){h->health=(int16_t)(h->health-a.damage);h->poison=256;h->hit=1;creature_blood(h,p,13,0,0,0);}
 creature_move(h,c,turn);if(p->status==2){p->health=-16384;p->flags|=0x100;}
}
