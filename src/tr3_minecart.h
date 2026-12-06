/* MineCartDynamics 453ca0. Angles and fixed-point speed retain PC widths. */
#include "tr3_minecart_angle_table.h"
/* GetAngle 483860 differs from the creature atan in sign and octant bias. */
static int tr3_minecart_angle(int z,int x){static const int offsets[]={0,-16384,-65535,49152,-32768,16384,32768,-49152};if(!x && !z)return 0;int oct=0;if(x<0){oct=4;x=-x;}if(z<0){oct+=2;z=-z;}if(z>x){int t=x;x=z;z=t;oct++;}while(z!=(int16_t)z){z>>=1;x>>=1;}int a=tr3_minecart_atan[(z<<11)/x]+offsets[oct];return (uint16_t)(a<0?a:-a);}
typedef struct {int velocity,floor,front,cx,cz,angle,start_yaw,fall,slope,flags,cooldown;} Tr3Minecart;
static void tr3_minecart_dynamics(Tr3Minecart *c,int *x,int *y,int *z,int *yaw,int *pitch,int *roll,int *speed,int track,int (*height)(void *,int,int),void *ctx,int (*sin14)(int),int (*angle)(int,int)){
 if(c->cooldown)c->cooldown=(uint8_t)(c->cooldown-1);
 if((track&384)==384 && !c->cooldown && (((*x&896)==512) || ((*z&896)==512))){if(c->velocity<61440){c->flags|=48;*speed=c->velocity=0;return;}c->cooldown=16;}
 if((track&384) && (track&384)!=384 && !c->cooldown && !(c->flags&6)){
  int choice=(((uint16_t)*yaw>>9)|(track&128))>>5;
  switch(choice){case 0:c->cx=(*x+4096)&~1023;c->cz=*z&~1023;break;case 1:c->cx=*x&~1023;c->cz=(*z-4096)|1023;break;case 2:c->cx=(*x-4096)|1023;c->cz=*z|1023;break;case 3:c->cx=*x|1023;c->cz=(*z+4096)&~1023;break;case 4:c->cx=(*x-4096)|1023;c->cz=*z&~1023;break;case 5:c->cx=*x&~1023;c->cz=(*z+4096)&~1023;break;case 6:c->cx=(*x+4096)&~1023;c->cz=*z|1023;break;case 7:c->cx=*x|1023;c->cz=(*z-4096)|1023;break;}
  c->angle=angle(c->cz-*z,c->cx-*x)&16383;c->start_yaw=(int16_t)*yaw;if(choice>=4 && c->angle)c->angle=16384-c->angle;c->flags|=(track&128)?2:4;
 }
 if(c->velocity<2560)c->velocity=2560;c->velocity-=c->slope*4;*speed=(int16_t)(c->velocity>>8);if(*speed<32)*speed=32;
 if(c->flags&6){c->angle=(int16_t)(c->angle+*speed*3);if(c->angle>16380){*yaw=(int16_t)(c->start_yaw+((c->flags&2)?-16384:16384));c->flags&=~6;}else *yaw=(int16_t)(c->start_yaw+((c->flags&2)?-c->angle:c->angle));
  if(c->flags&6){int sx=-sin14(*yaw+16384),sz=sin14(*yaw);if(c->flags&2){sx=-sx;sz=-sz;}*x=c->cx+((3584*sx)>>14);*z=c->cz+((3584*sz)>>14);}
 }else{*x+=(*speed*sin14(*yaw))>>14;*z+=(*speed*sin14(*yaw+16384))>>14;}
 c->floor=height(ctx,0,0);
 if(!c->fall){c->front=height(ctx,0,256);c->slope=(int16_t)(c->floor-c->front);*y=c->floor;}
 else if(*y>c->floor){*y=c->floor;c->fall=0;}
 else{c->fall=(int16_t)(c->fall+1025);if(c->fall>16128)c->fall=16128;*y+=c->fall>>8;}
 *pitch=(int16_t)(c->slope*32);
 if(c->flags&6)*roll=(int16_t)((c->flags&4)?-((*yaw&16383)**speed)>>9:((16384-(*yaw&16383))**speed)>>9);
 else *roll=(int16_t)(*roll-((int16_t)*roll>>3));
}
