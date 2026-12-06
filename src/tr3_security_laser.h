/* Owned LaraOnLOS 44f580 and laser colour update 44f7a0. */
static int tr3_laser_hit(const int a[3],const int b[3],const int lara[3],int yaw,const int bounds[6]){
 int swap=((uint16_t)(yaw+8192)&0x4000)!=0,xmin=bounds[swap?4:0],xmax=bounds[swap?5:1],zmin=bounds[swap?0:4],zmax=bounds[swap?1:5];
 int dx=b[0]-a[0],dy=b[1]-a[1],dz=b[2]-a[2],axis=abs(dz)>abs(dx)?2:0,den=axis?dz:dx,mask=0;if(!den)return 0;
 for(int i=0;i<2;i++){
  int along=lara[axis]-a[axis]+(axis?(i?zmax:zmin):(i?xmax:xmin));if((along^den)<0)continue;
  int y=(int32_t)((uint32_t)along*(uint32_t)dy)/den;if(y<=lara[1]-a[1]+bounds[2] || y>=lara[1]-a[1]+bounds[3])continue;
  int side=(int32_t)((uint32_t)along*(uint32_t)(axis?dx:dz))/den,base=lara[axis?0:2]-a[axis?0:2];
  if(side<base+(axis?xmin:zmin))mask|=1;else if(side>base+(axis?xmax:zmax))mask|=2;else return 1;
 }
 return mask==3;
}
static void tr3_laser_colours(uint8_t colors[32],uint32_t *random){
 for(int i=0;i<32;i++){int r=tr3_nav_random(random),add=r<1024?(r&15)+16:r<4096?r&7:!(r&0x70)?r&3:0;
  if(add){int v=(uint8_t)(colors[i]+add);colors[i]=(uint8_t)(v>127?127:v);}else colors[i]=colors[i]>16?(uint8_t)(colors[i]-(colors[i]>>3)):16;
 }
}
