#ifndef TR3_UPV_H
#define TR3_UPV_H
/* Owned SubUserControl 469320. Fixed-point velocities are 16.16. */
typedef struct {int state,goal,animation,frame,health,keys,can_exit;
 int velocity,turn,pitch_rate,pitch,y,flags,speed,sound,stop_sound,exit;} Tr3UpvInput;
static int upv_decay(int v,int amount){return v>0?(v>amount?v-amount:0):v<0?(v< -amount?v+amount:0):0;}
static void tr3_upv_input(Tr3UpvInput *s){
 s->sound=s->stop_sound=s->exit=0;
 switch(s->state){
 case 4:case 5:
  if(s->health<=0){s->goal=0;break;}
  if(s->keys&4)s->turn-=s->state==4?0x400000:0x200000;
  else if(s->keys&8)s->turn+=s->state==4?0x400000:0x200000;
  if(s->flags&2){if(s->pitch>9100)s->pitch-=182;else if(s->pitch<9100)s->pitch+=182;}
  else if(s->keys&1)s->pitch_rate-=0x16c0000;else if(s->keys&2)s->pitch_rate+=0x16c0000;
  if(s->state==5 && (s->keys&4096) && s->can_exit){s->goal=(s->flags&2)?2:9;s->flags&=~1;s->stop_sound=346;s->sound=348;}
  else if(s->keys&16){if((s->flags&2) && (s->keys&1) && s->pitch> -2730)s->flags|=4;if(s->state==4)s->velocity+=0x40000;else s->goal=4;}
  else if(s->state==4)s->goal=5;
  break;
 case 8:
  if(s->animation==11){s->pitch=(short)(s->pitch+182);s->y+=4;if(s->frame==30)s->sound=347;if(s->frame==50)s->flags|=1;}
  else if(s->animation==13){if(s->frame==30)s->sound=347;if(s->frame==42)s->flags|=1;}
  break;
 case 9:if(s->animation==12 && s->frame==42)s->exit=1;break;
 case 2:if(s->animation==9 && s->frame==51)s->exit=2;break;
 case 0:if(s->animation==0 && (s->frame==16 || s->frame==17)){s->exit=3;s->flags|=8;}s->speed=0;break;
 }
 if(s->flags&4){if(s->pitch> -2730)s->pitch=(short)(s->pitch-910);else s->flags&=~4;}
 s->velocity=upv_decay(s->velocity,0x18000);if(s->velocity>0x400000)s->velocity=0x400000;if(s->velocity< -0x400000)s->velocity=-0x400000;
 s->turn=upv_decay(s->turn,0x100000);if(s->turn>0x1c00000)s->turn=0x1c00000;if(s->turn< -0x1c00000)s->turn=-0x1c00000;
 s->pitch_rate=upv_decay(s->pitch_rate,0xb60000);if(s->pitch_rate>0x16c0000)s->pitch_rate=0x16c0000;if(s->pitch_rate< -0x16c0000)s->pitch_rate=-0x16c0000;
}
#endif
