#ifndef TR4_GAME_FOG_H
#define TR4_GAME_FOG_H
#include <math.h>
#include <stdint.h>
/* 487101..487189: fire sprites retain opaque specular alpha and fade their
   additive RGB from 12 to 20 sectors. They do not use radial fog bulbs. */
static inline int tr4g_fire_fade(int color,int depth,int scale){
 if(depth>12288)color=color*(20480-depth)>>13;
 return color*scale>>8;
}
/* 47fcf0. Matrix and near/far use 14-bit fixed point. A partially clipped
   box returns -1, which the fog caller (481c4f) deliberately accepts. */
static inline int tr4g_fog_bounds(const int16_t box[6],const int32_t m[12],int near_z,int far_z,int focal,int width,int height,const int clip[4]){
 if(m[11]>=far_z)return 0;
 int count=0;float xmin=1073741824.f,ymin=xmin,xmax=-xmin,ymax=-xmin;
 for(int corner=0;corner<8;corner++){
  double x=box[corner&1],y=box[2+((corner>>1)&1)],z=box[4+((corner>>2)&1)];
  float depth=(float)(m[8]*x+m[10]*z+m[9]*y+m[11]);
  if(depth<=near_z||depth>=far_z)continue;
  count++;double divisor=(double)depth/focal;if(divisor==0)divisor=1;
  float px=(float)(int)((m[2]*z+m[1]*y+m[0]*x+m[3])/divisor);
  float py=(float)(int)((m[6]*z+m[4]*x+m[5]*y+m[7])/divisor);
  if(px<xmin)xmin=px;if(px>xmax)xmax=px;if(py<ymin)ymin=py;if(py>ymax)ymax=py;
 }
 xmin+=width/2;xmax+=width/2;ymin+=height/2;ymax+=height/2;
 if(count<8||xmin<0||ymin<0||xmax>width-1||ymax>height-1)return -1;
 if(!count||xmin>clip[1]||ymin>clip[3]||xmax<clip[0]||ymax<clip[2])return 0;
 return 1;
}
/* 4821a2..482361, static fog bulb contribution to D3D specular alpha.
   View coordinates use the original positive-Z camera convention. */
static inline int tr4g_fog_alpha(const float center[3],float radius,int density,const float vertex[3],int alpha){
 float distance=sqrtf(center[0]*center[0]+center[1]*center[1]+center[2]*center[2]);
 if(radius<=0||distance<=0||vertex[2]<=0)return alpha;
 float scale=center[2]<vertex[2]?distance/vertex[2]:1.f;
 float delta[3],axis[3],t=0;
 for(int i=0;i<3;i++){delta[i]=vertex[i]*scale-center[i];axis[i]=center[i]*radius/distance;t+=delta[i]*axis[i];}
 t/=radius*radius;if(t< -1)return alpha;
 float square=0;for(int i=0;i<3;i++){float v=delta[i]-(t<0?0:t*axis[i]);square+=v*v;}
 if(square==0||square>=radius*radius)return alpha;
 int reduction=density-(int)lrintf(density*(1.f/(radius*radius))*square);
 return alpha<reduction?0:alpha-reduction;
}
#endif
