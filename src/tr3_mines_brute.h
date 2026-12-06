/* Owned object46 decisions, 434fdc..43537a. */
typedef struct {int state,goal,required,flags,max_turn,mood,ai,ahead,bite,distance,angle,pitch,targeted,lara_speed,touch,last_frame,guard,head,torso,pitch_out,damage,blood;uint32_t random;} Tr3MinesBrute;
static void tr3_mines_brute_decide(Tr3MinesBrute *s){
 switch(s->state){
 case 1:
  s->max_turn=s->flags=0;s->head=s->angle;
  if(s->ai&1){s->head=0;if(!(s->ai&8)){int r=tr3_nav_random(&s->random);if(r<256)s->guard|=6;else if(r<384)s->guard=(s->guard&~4)|2;else if(r<512)s->guard=(s->guard&~2)|4;s->head=(s->guard&6)==2?-16384:(s->guard&6)==4?16384:0;}s->goal=1;}
  else if(s->ai&4){s->goal=2;s->head=0;}
  else if(s->mood==2)s->goal=s->targeted || !s->ahead?3:1;
  else if(s->angle<8192 && s->angle> -8192 && s->distance>0x100000)s->goal=4;
  else if(s->bite && s->distance<0x100000){s->torso=s->angle;s->pitch_out=s->pitch;s->goal=s->angle<0?7:8;}
  else if(s->required)s->goal=s->required;else s->goal=s->distance<0x400000?2:3;break;
 case 2:
  s->max_turn=546;if(s->ahead)s->head=s->angle;
  if(s->ai&4){s->goal=2;s->head=0;}
  else if(s->bite && s->distance<1863225)s->goal=10;
  else if(s->mood==2 || s->mood==1)s->goal=3;break;
 case 3:
  s->max_turn=1092;if(s->ahead)s->head=s->angle;
  if((s->ai&1) || !s->mood || (s->mood==2 && !s->targeted && s->ahead) || (s->flags && s->ahead)){s->goal=1;s->flags=0;}
  else if(s->bite && s->distance<0x400000){s->goal=s->lara_speed?9:1;s->flags=0;}
  else if(s->distance<0x400000){s->goal=2;s->flags=0;}else s->flags=0;break;
 case 4:s->max_turn=546;break;
 case 5:case 6:s->max_turn=0;if(s->ahead){s->torso=s->angle;s->pitch_out=s->pitch;}if(s->touch&128){s->damage=20;s->blood=7;}break;
 case 7:case 8:case 9:case 10:
  s->max_turn=546;if(s->ahead){s->torso=s->angle;s->pitch_out=s->pitch;}
  if(!s->flags && (s->touch&(s->state==8?2048:128))){s->damage=s->state==8?80:100;s->blood=s->state==8?14:7;s->flags=1;}
  if(!s->bite || s->distance>=0x100000)s->goal=1;if(s->last_frame)s->flags=0;break;
 }
}
