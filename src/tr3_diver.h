#ifndef TR3_DIVER_H
#define TR3_DIVER_H
/* Owned DiverControl 423b19..423c15. Surface is GetWaterSurface + 512. */
typedef struct {int state,goal,flags,max_turn,mood,target_y,y,surface,fly,visible,shoot;} Tr3Diver;
static void tr3_diver_decide(Tr3Diver *d){
 d->shoot=0;
 switch(d->state){
 case 1:
  d->max_turn=546;
  if(d->target_y<d->surface && d->y<d->surface+d->fly)d->goal=2;
  else if(d->mood!=2 && d->visible)d->goal=4;
  break;
 case 4:
  d->flags=0;
  if(!d->visible || d->mood==2 || (d->target_y<d->surface && d->y<d->surface+d->fly))d->goal=1;
  else d->goal=3;
  break;
 case 2:
  d->max_turn=546;
  if(d->target_y>d->surface)d->goal=1;
  else if(d->mood!=2 && d->visible)d->goal=6;
  break;
 case 6:
  d->flags=0;d->goal=(!d->visible || d->mood==2 || d->target_y>d->surface)?2:7;
  break;
 case 3:case 7:
  if(!d->flags){d->shoot=1;d->flags=1;}
  break;
 }
}
#endif
