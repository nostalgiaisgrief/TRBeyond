/* WaspControl 4737e0: living state decisions. */
typedef struct {int state,goal,required,flags,max_turn,mood,ai,ahead,distance,touch,hit,alerted,y,floor,damage;uint32_t random;} Tr3TinnosWasp;
static void tr3_tinnos_wasp_decide(Tr3TinnosWasp *s){
 switch(s->state){
 case 2:s->y=s->floor;s->max_turn=182;if(s->hit || s->distance<0x900000 || s->alerted || s->ai==8)s->goal=3;break;
 case 1:s->y+=51;if(s->y>s->floor)s->y=s->floor;break;
 case 0:s->flags=0;s->max_turn=546;
  if(s->required)s->goal=s->required;
  else if(s->hit || tr3_nav_random(&s->random)<384 || s->ai==8)s->goal=7;
  else if((!s->mood || tr3_nav_random(&s->random)<128) && !s->alerted && s->ai!=8)s->goal=1;
  else if(s->ahead && s->distance<0x40000)s->goal=4;break;
 case 7:s->flags=0;s->max_turn=546;
  if(s->required)s->goal=s->required;
  else if((!s->mood || tr3_nav_random(&s->random)<128) && !s->alerted && s->ai!=8)s->goal=0;
  else if(s->ahead && s->distance<0x40000)s->goal=4;break;
 case 4:s->max_turn=546;if(s->ahead && s->distance<0x40000)s->goal=4;else{s->goal=0;if(s->distance>=0x40000)s->required=7;}
  if(!s->flags && (s->touch&0x1000)){s->damage=50;s->flags=1;}break;
 }
}
