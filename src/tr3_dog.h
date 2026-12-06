/* Owned dog controller 42423d..4245df. One decision RNG draw every live tick. */
typedef struct {int state,goal,required,flags,max_turn,mood,ai,ahead,bite,distance,touch,frame,hit,targeted,head,pitch,guard,damage;uint32_t random;} Tr3Dog;
static void tr3_dog_decide(Tr3Dog *d){
 int r=tr3_nav_random(&d->random);
 switch(d->state){
 case 0:case 8:
  d->head=d->pitch=0;if(d->mood && d->ai!=8)d->goal=1;
  else{d->flags=(int16_t)(d->flags+1);d->max_turn=0;if(d->flags>300 && r<128)d->goal=1;}break;
 case 1:case 9:
  if(d->state==9 && d->required){d->goal=d->required;break;}d->max_turn=0;
  if(d->ai&1){d->head=0;if(!(d->ai&8)){int v=tr3_nav_random(&d->random);if(v<256)d->guard|=6;else if(v<384)d->guard=(d->guard&~4)|2;else if(v<512)d->guard=(d->guard&~2)|4;d->head=(d->guard&6)==2?-16384:(d->guard&6)==4?16384:0;}if(!(tr3_nav_random(&d->random)&255))d->goal=d->state==1?9:1;}
  else if(d->state==9 && r<128)d->goal=1;
  else if(d->ai&4)d->goal=d->state==1?2:1;
  else if(d->mood==2){if(d->targeted || !d->ahead || d->hit){d->required=3;d->goal=9;}else d->goal=1;}
  else if(!d->mood){d->flags=0;d->max_turn=182;if(r<256 && (d->ai&8) && d->state==1){d->goal=8;d->flags=0;}else if(r<4096)d->goal=d->state==1?2:1;else if(!(r&31))d->goal=7;}
  else{d->required=3;if(d->state==1)d->goal=9;}break;
 case 2:d->max_turn=546;d->goal=(d->ai&4)?2:!d->mood && r<256?1:5;break;
 case 3:
  d->max_turn=1092;if(d->mood==2){if(!d->targeted && d->ahead)d->goal=9;}
  else if(!d->mood)d->goal=9;else if(d->bite && d->distance<0x100000)d->goal=6;else if(d->distance<0x240000){d->required=5;d->goal=9;}break;
 case 5:
  d->max_turn=546;if(!d->mood)d->goal=9;else if(d->mood==2)d->goal=3;
  else if(d->bite && d->distance<0x2c4e4){d->goal=12;d->required=5;}else if(d->distance>0x240000 || d->hit)d->goal=3;break;
 case 6:if(d->bite && (d->touch&0x6648) && d->frame>=4 && d->frame<=14)d->damage=50;d->goal=3;break;
 case 12:if(d->bite && (d->touch&0x48) && ((d->frame>=9 && d->frame<=12) || (d->frame>=22 && d->frame<=25)))d->damage=12;break;
 case 7:d->head=d->pitch=0;break;
 }
}
