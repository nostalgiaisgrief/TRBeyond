/* LaraWaterCurrent 44f310..44f4b2; camera records store sink strength in
   their room field. Velocities retain signed 16-bit wrapping. */
static void tr3_current_move(int position[3],int velocity[2],const int sink[4]){
 if(sink){
  int angle=((fish_angle(position[0]-sink[0],position[2]-sink[2])-16384)>>4)&4095;
  velocity[0]=(int16_t)(velocity[0]+((((tr3_visual_trig[angle*2]*sink[3])>>2)-velocity[0])>>4));
  velocity[1]=(int16_t)(velocity[1]+((((tr3_visual_trig[angle*2+1]*sink[3])>>2)-velocity[1])>>4));
  position[1]+=(sink[1]-position[1])>>4;
 }else for(int i=0;i<2;i++){
  int magnitude=abs(velocity[i]),shift=magnitude>16?4:magnitude>8?3:2;
  velocity[i]=(int16_t)(velocity[i]-(velocity[i]>>shift));if(abs(velocity[i])<4)velocity[i]=0;
 }
 position[0]+=velocity[0]>>8;position[2]+=velocity[1]>>8;
}
