/* Owned 40e5e4..40eae7: Nevada baton guard decisions (object 65). */
typedef struct {int state,goal,required,flags,max_turn,mood,ai,alerted,reached,ahead,bite,distance,lara_distance,lara_angle,angle,pitch,turn,touch,hit,targeted,guard,head,torso_yaw,torso_pitch,tilt,damage;uint32_t random;} Tr3Baton;
static void tr3_baton_decide(Tr3Baton *d){
 int follow=(d->ai&16) && (d->reached || d->lara_distance>0x400000);
 switch(d->state){
 case 1:case 5:
  if(d->state==5){if(d->alerted){d->goal=1;break;}if(d->goal==10){d->goal=1;break;}}
  d->flags=0;d->max_turn=0;d->head=d->lara_angle;
  if(d->ai&1){d->head=0;if(!(d->ai&8)){int r=tr3_nav_random(&d->random);if(r<256)d->guard|=6;else if(r<384)d->guard=(d->guard&~4)|2;else if(r<512)d->guard=(d->guard&~2)|4;d->head=(d->guard&6)==2?-16384:(d->guard&6)==4?16384:0;}if(!(tr3_nav_random(&d->random)&255))d->goal=d->state==1?5:1;}
  else if(d->ai&4)d->goal=2;
  else if(d->mood==2)d->goal=d->targeted || !d->ahead?10:1;
  else if(!d->mood || follow)d->goal=d->required?d->required:d->ahead?1:10;
  else d->goal=d->bite && d->distance<0x1c639?7:d->bite && d->distance<0x718e4?6:d->bite && d->distance<0x100000?2:10;
  break;
 case 2:d->max_turn=910;d->head=d->lara_angle;
  if(d->ai&4){d->goal=2;d->head=0;}else if(d->mood==2)d->goal=10;
  else if(!d->mood){if(tr3_nav_random(&d->random)<256){d->required=5;d->goal=1;}}
  else d->goal=d->bite && d->distance<0x1c639?1:d->bite && d->distance<0x100000?4:10;break;
 case 10:if(d->ahead)d->head=d->angle;d->max_turn=1092;d->tilt=d->turn/2;
  if(d->ai&1)d->goal=5;else if(d->mood==2){if(!d->targeted && d->ahead)d->goal=1;}
  else if(follow)d->goal=1;else if(!d->mood || (d->ahead && d->distance<0x100000))d->goal=2;break;
 case 4:case 6:case 7:
  if(d->ahead){d->torso_yaw=d->angle;d->torso_pitch=d->pitch;}d->max_turn=910;d->flags=0;
  if(d->state==7)d->goal=d->bite && d->distance<0x1c639?9:1;
  else if(d->state==6)d->goal=d->ahead && d->distance<0x718e4?8:1;
  else d->goal=d->bite && d->distance<0x100000?3:2;break;
 case 3:case 8:case 9:
  if(d->ahead){d->torso_yaw=d->angle;d->torso_pitch=d->pitch;}d->max_turn=910;
  if((d->state==3?d->flags!=2:!d->flags) && (d->touch&0x2400)){d->damage=d->state==3?50:40;d->flags=d->state==3?2:1;}
  if(d->state==8 && d->ahead && d->distance>0x718e4 && d->distance<0x100000)d->goal=3;break;
 }
}
