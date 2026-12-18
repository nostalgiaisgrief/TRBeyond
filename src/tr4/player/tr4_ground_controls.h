/* Additional dry, unarmed controls from the supplied executable. */
static Tr4GQuery ahead_query(const Tr4GWorld *w,const Tr4GPlayer *p,int angle,int distance,int height){
 return tr4g_query(w,p->room,p->x+mul_shift(tr4g_sin(w,angle),distance,14),p->y-height,p->z+mul_shift(tr4g_cos(w,angle),distance,14));
}
static void turn_control(Tr4GPlayer *p,unsigned input,int limit){
 if(input&TR_LEFT){p->turn=(int16_t)(p->turn-409);if(p->turn< -limit)p->turn=(int16_t)-limit;}
 else if(input&TR_RIGHT){p->turn=(int16_t)(p->turn+409);if(p->turn>limit)p->turn=(int16_t)limit;}
}
static int extra_control(const Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 int mode=p->state;
 if(mode==65){turn_control(p,input,1456);if(input&TR_LEFT)p->roll=(int16_t)clamp(p->roll-273,-2002,2002);else if(input&TR_RIGHT)p->roll=(int16_t)clamp(p->roll+273,-2002,2002);p->goal=(input&TR_FORWARD)&&p->health>0?(p->water_status?65:1):2;return 1;}
 if(mode==2&&p->water_status==4&&(input&TR_FORWARD)){Tr4GQuery q=ahead_query(w,p,p->yaw,104,762);if(q.floor-p->y> -383&&q.floor-p->y<383){turn_control(p,input,1456);p->goal=65;}else {p->goal=2;vault_control(w,p,input);}return 1;}
 if(mode==97){if(p->frame==w->animations[p->animation].end-1)p->gun_status=0;return 1;}
 if(mode==1){if(input&TR_ROLL){set_animation(w,p,146);p->frame+=2;p->goal=2;return 1;}if(input&TR_CROUCH){p->goal=71;return 1;}}
 if(mode==2){
  if((input&(TR_FORWARD|TR_ACTION))==(TR_FORWARD|TR_ACTION)&&vault_control(w,p,input))return 1;
  if(input&TR_ROLL){set_animation(w,p,146);p->frame+=2;p->goal=2;return 1;}
  if(input&TR_CROUCH){p->goal=71;return 1;}
  if(!(input&(TR_FORWARD|TR_JUMP))&&(input&TR_BACK)){
   p->goal=2;Tr4GQuery q=ahead_query(w,p,p->yaw+32768,104,762);int floor=q.floor-p->y;
   if(input&TR_WALK){if(floor> -383&&floor<383&&q.type!=2){p->goal=16;turn_control(p,input,728);}}
   else if(floor> -383)p->goal=5;return 1;
  }
  if(!(input&(TR_FORWARD|TR_BACK|TR_JUMP))&&(input&(TR_STEP_LEFT|TR_STEP_RIGHT))){
   int left=(input&TR_STEP_LEFT)!=0;Tr4GQuery q=ahead_query(w,p,p->yaw+(left?-16384:16384),116,762);int floor=q.floor-p->y;
   p->goal=floor> -128&&floor<128&&q.type!=2&&q.ceiling<=p->y-762?(left?22:21):2;return 1;
  }
 }
 if(mode==5||mode==16||mode==21||mode==22){
  if(mode==5)p->goal=2;else if(mode==16)p->goal=(input&TR_BACK)&&(input&TR_WALK)?16:2;
  else if(!(input&(mode==21?TR_STEP_RIGHT:TR_STEP_LEFT)))p->goal=2;
  turn_control(p,input,mode==5?1092:728);return 1;
 }
 if(mode==71||mode==72){if((input&3)&&((input&TR_CROUCH)||p->low_clearance)&&!p->gun_status&&(p->animation==222||p->animation==245))p->goal=80;return 1;}
 if(mode==80){if(p->health<=0)p->goal=8;else if(p->animation==258)p->gun_status=1;return 1;}
 if(mode==11){if(p->fall>131)p->goal=9;return 1;}
 if(mode==10)return 1;
 if(mode==30||mode==31){if(!(input&(mode==30?(TR_LEFT|TR_STEP_LEFT):(TR_RIGHT|TR_STEP_RIGHT))))p->goal=10;return 1;}
 if(mode==81||mode==86){
  if(!(input&(mode==81?TR_FORWARD:TR_BACK))||(mode==81&&!(input&TR_CROUCH)&&!p->low_clearance))p->goal=80;
  else {unsigned steering=input;if(mode==86)steering=(input&~12u)|((input&TR_LEFT)?TR_RIGHT:0)|((input&TR_RIGHT)?TR_LEFT:0);turn_control(p,steering,546);}return 1;
 }
 if(mode==84||mode==85||mode==105||mode==106){int left=mode==84||mode==105;p->yaw=(int16_t)(p->yaw+(left?-273:273));if(!(input&(left?TR_LEFT:TR_RIGHT)))p->goal=(int16_t)(mode>=105?71:80);return 1;}
 return 0;
}
