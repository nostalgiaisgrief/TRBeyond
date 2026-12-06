/* Owned BoatUserControl 412330 and DoDynamics 413390. */
static int tr3_boat_vertical(int height,int fall,int *y){
 if(height>*y){*y+=fall;if(*y>height){*y=height;return 0;}return fall+6;}
 fall+=(height-fall-*y)>>3;if(fall< -20)fall=-20;if(*y>height)*y=height;return fall;
}
static int tr3_boat_input(int *turn,int *speed,int y,int water,unsigned keys){
 int damp=1;if(y<water-128 || water==-32512)return damp;
 int left=(keys&0x404)!=0,right=(keys&0x808)!=0,reverse=(keys&16)!=0;
 if((keys&(4096|512)) && !*speed){if((left || right) && !(keys&4096))*speed=20;return damp;}
 if((left && !reverse) || (right && reverse)){*turn=*turn>0?*turn-45:*turn-22;if(*turn< -728)*turn=-728;damp=0;}
 else if((right && !reverse) || (left && reverse)){*turn=*turn<0?*turn+45:*turn+22;if(*turn>728)*turn=728;damp=0;}
 if(reverse){if(*speed>0)*speed-=5;else if(*speed> -20)*speed-=2;}
 else if(keys&64){int limit=(keys&0x60000000u)?185:(keys&128)?36:110;if(*speed<limit)*speed+=(*speed*5)/(limit*2)+2;else if(*speed>limit+1)(*speed)--;}
 else if(*speed>=0 && *speed<20 && (left || right)){if(!*speed && !(keys&4096))*speed=20;}
 else if(*speed>1)(*speed)--;else *speed=0;
 return damp;
}
