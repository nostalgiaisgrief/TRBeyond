/* MonkeyControl, owned PC tomb3.exe 455ffd..456934. Angles are signed
   engine angles; squared distances and RNG ordering are intentional. */
#ifndef TR3_MONKEY_H
#define TR3_MONKEY_H
typedef struct {
 int state,goal,required,max_turn,flags,yaw,head,tilt;
 int ai,mood,reached,targeted,distance,lara_distance,ahead,bite,angle;
 int enemy_object,enemy_above,enemy_near,enemy_present,touch,damage;
 uint32_t random;
} Tr3Monkey;
static void tr3_monkey_decide(Tr3Monkey *m){
 int follow=(m->ai&16) && (m->reached || m->lara_distance>0x400000);
 int angle=m->angle>1274?1274:m->angle< -1274?-1274:m->angle;
 switch(m->state){
 case 6:case 3:{
  int sit=m->state==6;m->flags=0;m->max_turn=0;
  if(m->ai&1){if(!(tr3_nav_random(&m->random)&15))m->goal=(tr3_nav_random(&m->random)&1)?(sit?8:10):(sit?7:6);break;}
  if(m->ai&4){m->goal=2;break;}
  if(m->mood==2){if(sit)m->goal=3;else m->goal=m->targeted || !m->ahead?4:3;break;}
  if(!m->mood){
   if(m->required)m->goal=m->required;
   else if(!(tr3_nav_random(&m->random)&15))m->goal=2;
   else if(!(tr3_nav_random(&m->random)&15))m->goal=(tr3_nav_random(&m->random)&1)?(sit?8:10):(sit?7:6);
   break;
  }
  if(follow){m->goal=m->required?m->required:m->ahead?6:sit?3:4;break;}
  if(sit){m->goal=3;break;}
  if(m->bite && m->distance<0x1c639)m->goal=m->enemy_above?13:12;
  else if(m->bite && m->distance<0x718e4)m->goal=14;
  else if(!m->bite && m->distance<0x718e4 && m->enemy_present && m->enemy_object!=0 && m->enemy_object!=76 && m->enemy_object!=79 && m->enemy_near)m->goal=5;
  else if(m->bite && m->distance<0x100000)m->goal=9;
  else m->goal=4;
  break;
 }
 case 2:
  m->max_turn=1274;
  if(m->ai&4)m->goal=2;
  else if(m->mood==2)m->goal=4;
  else if(!m->mood){if(tr3_nav_random(&m->random)<256)m->goal=6;}
  else m->goal=3;
  break;
 case 4:
  m->max_turn=2002;
  if(m->ai&1)m->goal=3;
  else if(m->mood==2){if(!m->targeted && m->ahead)m->goal=3;}
  else if(follow)m->goal=3;
  else if(!m->mood)m->goal=9;
  else if(m->distance<0x718e4)m->goal=3;
  else if(m->bite && m->distance<0x100000)m->goal=9;
  break;
 case 12:case 13:case 14:
  if(m->ahead)m->head=m->angle;
  m->max_turn=0;m->yaw=(int16_t)(m->yaw+angle);
  if(m->state!=14 && !m->flags && (m->enemy_object==0?(m->touch&0x2400):m->enemy_near)){
   m->damage=m->enemy_object==0?40:20;m->flags=1;
  }
  if(m->state==13)m->yaw=(int16_t)(m->yaw+angle);
  if(m->state!=12 && m->flags!=1 && (m->enemy_object==0?(m->touch&0x2400):m->enemy_near)){
   m->damage=m->enemy_object==0?50:25;m->flags=1;
  }
  break;
 }
}
#endif
