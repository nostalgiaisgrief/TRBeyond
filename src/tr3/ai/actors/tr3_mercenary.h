/* Crash Site mercenaries have no AI marker bits. Owned 410228..4106c0,
   with Targetable supplied by the original LOS/bounds pipeline. */
#ifndef TR3_MERCENARY_H
#define TR3_MERCENARY_H
typedef struct {
 int state,goal,flags,max_turn,mood,alerted,ahead,distance,zones_equal,targetable;
 int angle,pitch,lara_angle,turn,animation_offset,yaw,head,torso_yaw,torso_pitch,tilt,shoot;
 uint32_t random;
} Tr3Mercenary;
typedef struct {int distance,speed,angle,targetable,hit,valid;uint32_t random;} Tr3EnemyShot;
/* ShotLara miss callback 45b7c0, before the ricochet consumes random values. */
static void tr3_enemy_miss(uint32_t *random,int x,int floor,int z,int point[3]){
 point[0]=x+((tr3_nav_random(random)-16384)*512)/32767;
 point[1]=floor;
 point[2]=z+((tr3_nav_random(random)-16384)*512)/32767;
}
/* ShotLara 45b870..45b935. Preserve the original 32-bit intermediate wrap
   when estimating lateral movement, including its unusual shift by 26. */
static void tr3_enemy_shot(Tr3EnemyShot *s){
 s->hit=s->valid=0;if(s->distance>0x4000000 || !s->targetable)return;
 s->valid=1;
 int side=(int32_t)((uint32_t)((sine(s->angle)*s->speed)>>14)<<26)/300;
 int adjusted=(int32_t)((uint32_t)side*side+(uint32_t)s->distance);
 if(adjusted>0x4000000)return;
 int chance=8192+(0x4000000-s->distance)/3276;
 s->hit=tr3_nav_random(&s->random)<chance;
}
static void tr3_mercenary_decide(Tr3Mercenary *t){
 switch(t->state){
 case 1:
  t->flags=t->max_turn=0;t->head=t->lara_angle;
  if(t->animation_offset==17)t->yaw=(int16_t)(t->yaw+(abs(t->angle)<1820?t->angle:t->angle<0?-1820:1820));
  if(t->mood==2)t->goal=3;
  else if(t->targetable)t->goal=t->distance>=0x900000 && t->zones_equal?2:tr3_nav_random(&t->random)<16384?8:10;
  else if(!t->alerted && !t->mood)t->goal=1;
  else t->goal=t->mood && t->distance>0x400000?3:2;
  break;
 case 4:
  t->flags=t->max_turn=0;t->head=t->lara_angle;
  if(t->targetable)t->goal=5;
  else if(t->mood || !t->ahead)t->goal=1;
  break;
 case 2:
  t->flags=0;t->head=t->lara_angle;t->max_turn=910;
  if(t->mood==2)t->goal=3;
  else if(t->targetable)t->goal=t->distance<0x900000 || !t->zones_equal?1:9;
  else if(!t->mood){if(t->ahead)t->goal=1;}
  else if(t->distance>0x400000)t->goal=3;
  break;
 case 3:
  if(t->ahead)t->head=t->angle;
  t->max_turn=1820;t->tilt=t->turn/2;
  if(t->mood!=2 && (t->targetable || !t->mood || (t->mood==3 && t->distance<0x400000)))t->goal=2;
  break;
 case 8:case 10:case 9:
  t->flags=0;
  if(t->ahead){t->torso_yaw=t->angle;t->torso_pitch=t->pitch;t->goal=t->targetable?(t->state==9?6:t->state==8?5:11):(t->state==9?2:1);}
  break;
 case 11:
  if(t->goal!=1 && (t->mood==2 || t->distance>0x900000 || !t->targetable))t->goal=1;
  /* Fall through: standing/running bursts share the six-tick cadence. */
 case 5:case 6:
  if(t->ahead){t->torso_yaw=t->angle;t->torso_pitch=t->pitch;}
  if(!t->flags){t->shoot=1;t->flags=5;}else t->flags=(int16_t)(t->flags-1);
  break;
 }
}
#endif
