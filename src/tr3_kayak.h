/* Kayak paddle states: owned 43cc48..43d430. Velocities use 16.16 units. */
#ifndef TR3_KAYAK_H
#define TR3_KAYAK_H
typedef struct {
 int state,goal,required,animation,frame,velocity,turn,stationary,forward,stroke,flags;
 int current,x_current,z_current,exit_left,exit_right,tick;
 unsigned keys;
 int paddle_x,paddle_z,paddle,mesh_swap,dismount,speed;
} Tr3KayakInput;
static int tr3_kayak_float(int height,int fall,int *y){
 if(height>*y){*y+=fall;if(*y>height){*y=height;return 0;}return fall+6;}
 int accel=(height-*y)*4;if(accel< -80)accel=-80;fall+=(accel-fall)>>3;if(*y>height)*y=height;return fall;
}
static void tr3_kayak_input(Tr3KayakInput *t){
 unsigned k=t->keys;int moving=t->velocity || t->x_current || t->z_current;
 switch(t->state){
 case 1:
  if((k&4096) && !t->current && !t->x_current && !t->z_current){
   if((k&4) && t->exit_left){t->goal=9;t->required=13;}
   else if((k&8) && t->exit_right){t->goal=9;t->required=14;}
  }else if(k&1){t->goal=3;t->stationary=0;t->forward=1;}
  else if(k&2)t->goal=0;
  else if(k&12){t->goal=k&4?2:3;t->stationary=!t->velocity;t->forward=0;}
  else if((k&1024) && moving)t->goal=10;
  else if((k&2048) && moving)t->goal=11;
  break;
 case 2:case 3:{
  int left=t->state==2,sign=left?-1:1;
  if(t->forward){
   if(!t->frame)t->stroke=0;
   if(t->frame==2 && !(t->stroke&128))t->stroke=(int8_t)(t->stroke+1);
   else if(t->frame>2)t->stroke&=127;
   if(!(k&1))t->goal=1;
   else if(!(k&(left?4:8)) || (t->stroke&127)>=2)t->goal=left?3:2;
  }else if(!(k&(left?4:8)))t->goal=1;
  if(t->frame==7){
   int amount=t->forward?0x800000:t->stationary?0x1000000:0xc00000,limit=t->forward || t->stationary?0x1000000:0xc00000;
   t->turn+=sign*amount;if(left && t->turn< -limit)t->turn=-limit;if(!left && t->turn>limit)t->turn=limit;
   if(t->forward)t->velocity+=0x180000;else if(!t->stationary)t->velocity+=0x100000;
  }
  if(t->frame>6 && t->frame<24 && (t->frame&1)){t->paddle=1;t->paddle_x=sign*384;t->paddle_z=-64;}
  break;
 }
 case 0:
  if(!(k&2))t->goal=1;
  if(t->animation==2){
   if(t->frame==8){t->turn+=0x800000;t->velocity-=0x180000;}
   if(t->frame==31){t->turn-=0x800000;t->velocity-=0x180000;}
   if((t->frame&1) && (t->frame<15 || (t->frame>=20 && t->frame<=34))){t->paddle=1;t->paddle_x=t->frame<15?384:-384;t->paddle_z=-128;}
  }break;
 case 10:case 11:{
  int left=t->state==10,sign=left?-1:1;
  if(!(k&(left?1024:2048)) || !moving)t->goal=1;
  else if(t->animation==(left?26:27)){
   if(t->velocity>=0){t->turn+=sign*0x200000;if(left && t->turn< -0x1000000)t->turn=-0x1000000;if(!left && t->turn>0x1000000)t->turn=0x1000000;t->velocity-=32768;if(t->velocity<0)t->velocity=0;}
   if(t->velocity<0){t->turn-=sign*0x200000;t->velocity+=32768;if(t->velocity>0)t->velocity=0;}
   if(!(t->tick&3)){t->paddle=1;t->paddle_x=sign*256;t->paddle_z=-256;}
  }break;
 }
 case 4:if(t->animation==4 && t->frame==24 && !(t->flags&128)){t->flags|=128;t->mesh_swap=1;}break;
 case 9:if(t->animation==14 && t->frame==27 && (t->flags&128)){t->flags&=127;t->mesh_swap=-1;}t->goal=t->required;break;
 case 13:case 14:if(t->animation==(t->state==13?24:32) && t->frame==83){t->dismount=t->state==13?-1:1;t->goal=9;}break;
 }
 if(t->velocity>0){t->velocity-=32768;if(t->velocity<0)t->velocity=0;}
 else if(t->velocity<0){t->velocity+=32768;if(t->velocity>0)t->velocity=0;}
 t->velocity=bounded(t->velocity,-0x380000,0x380000);t->speed=t->velocity>>16;
 if(t->turn>=0){t->turn-=0x50000;if(t->turn<0)t->turn=0;}else{t->turn+=0x50000;if(t->turn>0)t->turn=0;}
}
#endif
