#ifndef TR3_SOPHIA_H
#define TR3_SOPHIA_H
/* Owned 450c11..450f09: rooftop movement and attack selection. */
typedef struct {
 int state,goal,required,flags,max_turn,mood,ai,reached,alerted;
 int ahead,bite,distance,lara_distance,lara_angle,angle,turn;
 int y,lara_y,timer,charged,yaw,route,head,tilt;
 unsigned random;
} Tr3Sophia;
static void tr3_sophia_decide(Tr3Sophia *d){
 d->head=d->tilt=0;
 switch(d->state){
 case 1:
  d->yaw=(int16_t)(d->yaw+(d->lara_angle>728?728:d->lara_angle< -728?-728:d->lara_angle));
  if(d->alerted){d->goal=1;break;}
  d->flags=d->max_turn=0;
  if(d->reached){d->reached=0;d->ai|=2;d->route=(int16_t)(d->route+8192);}
  d->head=d->lara_angle;
  if(d->ai&1){if((d->lara_angle< -12288 || d->lara_angle>12288) && d->y> -11776){d->goal=2;d->max_turn=728;}break;}
  if(d->y<=-11776 || d->y<d->lara_y){if(!(tr3_nav_random(&d->random)&15) && !d->charged && d->timer){d->goal=7;break;}}
  if(!d->reached && d->lara_y<=d->y && d->y> -11776){
   if(d->ai&4)d->goal=2;
   else if(d->mood==2 || d->y>d->lara_y)d->goal=3;
   else if(!d->mood || ((d->ai&16) && d->lara_distance>0x400000))d->goal=d->required?d->required:d->ahead?1:3;
   else d->goal=d->bite && d->distance<0x100000?2:3;
  }else d->goal=d->charged?5:!d->timer?4:8;
  break;
 case 2:
  d->head=d->lara_angle;d->flags=0;d->max_turn=728;
  if((d->ai&1) || (d->reached && !(d->ai&16)))d->goal=1;
  else if(d->ai&4){d->goal=2;d->head=0;}
  else if(d->mood==2)d->goal=3;
  else if(!d->mood){if(tr3_nav_random(&d->random)<256){d->required=7;d->goal=1;}}
  else if(d->distance>0x100000)d->goal=3;
  break;
 case 3:
  if(d->ahead)d->head=d->angle;d->max_turn=1274;d->tilt=d->turn/2;
  if((d->ai&1) || (d->reached && !(d->ai&16)))d->goal=1;
  else if(d->mood!=2){
   if((d->ai&16) && (d->reached || d->lara_distance>0x400000))d->goal=1;
   else if(!d->mood || (d->ahead && d->distance<0x100000))d->goal=2;
  }
  break;
 }
}
#endif
