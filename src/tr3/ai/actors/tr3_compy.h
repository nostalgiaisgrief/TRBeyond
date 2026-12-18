/* CompyControl state decisions, owned tomb3.exe 41fb26..41fcd8.
   Pack fear/aggression and target selection precede this block. */
#ifndef TR3_COMPY_H
#define TR3_COMPY_H
typedef struct {
 int state,goal,max_turn,flags,mood,ahead,distance,angle,marker,aggressive,touch;
 int damage,blood;uint32_t random;
} Tr3Compy;
typedef struct {
 int fear,aggressive,delay,mood,age,index,enemy_facing,lara_speed,lara_state,hit,zones_equal;
 uint32_t random;
} Tr3CompyPack;
/* Shared globals 6e2a18/6e28c8 and per-item item_flags[0], hit_points timer.
   41f8cd..41f994 and 41faf5..41fb26. */
static void tr3_compy_pack(Tr3CompyPack *p){
 if(!p->fear && !p->aggressive &&
    ((p->enemy_facing<12288 && p->enemy_facing> -12288 && p->lara_speed>15) || p->lara_state==45 || p->hit)){
  p->delay=(p->index&7)*4;p->fear=280;
 }else if(p->fear){
  if(p->delay>0)p->delay=(int16_t)(p->delay-1);
  else{p->mood=2;p->fear--;}
  if(tr3_nav_random(&p->random)<31 && p->age>180)p->aggressive=1;
 }else p->mood=p->zones_equal?1:0;
 p->age=(int16_t)(p->age+1);
 if(p->hit && p->age>200 && tr3_nav_random(&p->random)<3100)p->aggressive=1;
}
static void tr3_compy_decide(Tr3Compy *t){
 switch(t->state){
 case 0:
  t->flags&=~1;t->max_turn=546;
  if(t->mood==1){
   if(t->ahead && t->distance<0x718e4){
    if(!t->aggressive)t->goal=0;
    else t->goal=tr3_nav_random(&t->random)<16384?3:2;
   }else if(t->distance>0xff801-t->aggressive*0x718e4)t->goal=1;
  }else if(!t->mood){
   if(t->ahead && t->distance<0x552ab && t->marker)t->goal=tr3_nav_random(&t->random)<16384?3:2;
   else if(t->distance>0x552ab)t->goal=1;
  }else t->goal=tr3_nav_random(&t->random)<4096?2:1;
  break;
 case 1:
  t->flags&=~1;t->max_turn=1820;
  if(t->angle<12288 && t->angle> -12288 && t->distance<0xff801-t->aggressive*0x718e4)t->goal=0;
  break;
 case 2:case 3:
  t->max_turn=1820;
  if(!(t->flags&1)){
   if((t->touch&4) && t->aggressive){t->flags|=1;t->damage=90;t->blood=1;}
   else if(t->distance<0x1c639 && t->ahead && t->marker && t->mood!=1){t->flags|=1;t->blood=1;}
  }
  break;
 }
}
#endif
