/* Owned Willard decisions 472400..472bcb. Arena targeting is supplied by the caller. */
typedef struct {int state,goal,health,flags,max_turn,frame,artifacts,vulnerable,timer,direction,wanted,off_path,node_distance,distance,ahead,bite,lara_alive,touch,damage,turnaround,shoot,blood;unsigned random;} Tr3Willard;
static void tr3_willard_decide(Tr3Willard *s){
 if(s->health<=0){s->max_turn=0;switch(s->state){case 0:s->goal=4;break;case 4:s->timer=280;break;case 5:if(s->timer--<0)s->goal=6;break;case 6:s->health=200;if(s->artifacts==4)s->vulnerable=1;s->max_turn=364;break;default:s->goal=0;break;}return;}
 if(s->touch)s->damage=10;
 switch(s->state){
 case 0:s->max_turn=s->flags=0;if(s->direction!=s->wanted)s->goal=9;else if(s->off_path && s->ahead && s->node_distance<0x1000000 && s->lara_alive)s->goal=10;else s->goal=s->bite && s->distance<0x400000?2:1;break;
 case 1:s->max_turn=910;s->flags=0;if(s->direction!=s->wanted || (s->off_path && s->ahead && s->node_distance<0x1000000))s->goal=0;else if(s->bite && s->distance<0x240000)s->goal=(tr3_nav_random(&s->random)&3)==1?0:s->frame<30?8:7;break;
 case 9:s->max_turn=s->flags=0;if(s->frame==51){s->turnaround=1;s->direction=-s->direction;}break;
 case 2:s->max_turn=364;if(!s->flags && (s->touch&0x900000)){s->damage+=440;s->flags=1;s->blood=3;}break;
 case 7:case 8:if(!s->flags && (s->touch&0x900000)){s->damage+=220;s->flags=1;s->blood=3;}s->goal=s->bite && !(s->off_path && s->node_distance<0x1000000) && s->distance<0x240000?(s->state==7?8:7):1;break;
 case 3:s->blood=s->frame==0 || s->frame==43 || s->frame==95 || s->frame==105?1:s->frame==61 || s->frame==91 || s->frame==101?2:0;break;
 case 10:s->max_turn=364;s->shoot=s->frame==40 && s->lara_alive;break;
 }
}
