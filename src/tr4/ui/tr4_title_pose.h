#ifndef TR4_TITLE_POSE_H
#define TR4_TITLE_POSE_H
#include "../media/tr4_cutscene.h"
#include "tr4_title_geometry.h"
typedef struct {int32_t m[12];} Tr4PoseMatrix;
static inline void tr4_pose_translate(Tr4PoseMatrix *m,int x,int y,int z){
 for(int row=0;row<3;row++){int32_t *p=m->m+row*4;p[3]=(int32_t)((uint32_t)p[3]+(uint32_t)p[0]*(uint32_t)x+(uint32_t)p[1]*(uint32_t)y+(uint32_t)p[2]*(uint32_t)z);}
}
static inline void tr4_pose_rotate(const Tr4Geometry *w,Tr4PoseMatrix *m,int angle,int axis){
 if(!(uint16_t)angle)return;int sine=tr4_geo_sin(w,angle),cosine=tr4_geo_cos(w,angle),i=(axis+1)%3,j=(axis+2)%3;
 for(int row=0;row<3;row++){int32_t *p=m->m+row*4;uint32_t x=(uint32_t)p[i],y=(uint32_t)p[j];p[i]=(int32_t)(x*(uint32_t)cosine+y*(uint32_t)sine)>>14;p[j]=(int32_t)(y*(uint32_t)cosine-x*(uint32_t)sine)>>14;}
}
static inline int tr4_cut_pose(const Tr4Geometry *w,const TrCutTrack *track,const int32_t bones[][4],unsigned count,Tr4PoseMatrix out[32]){
 if(!count||count>32||track->count!=(int)count+1)return 0;
 Tr4PoseMatrix m={{16384,0,0,0,0,16384,0,0,0,0,16384,0}},stack[32];unsigned depth=0;
 tr4_pose_translate(&m,(int16_t)(3*track->nodes[0].value[0]),(int16_t)(3*track->nodes[0].value[1]),(int16_t)(3*track->nodes[0].value[2]));
 for(unsigned joint=0;joint<count;joint++){
  if(joint){const int32_t *b=bones[joint-1];if(b[0]&1){if(!depth)return 0;m=stack[--depth];}if(b[0]&2){if(depth>=32)return 0;stack[depth++]=m;}tr4_pose_translate(&m,b[1],b[2],b[3]);}
  const int16_t *v=track->nodes[joint+1].value;
  tr4_pose_rotate(w,&m,v[1]*64,1);tr4_pose_rotate(w,&m,v[0]*64,0);tr4_pose_rotate(w,&m,v[2]*64,2);out[joint]=m;
 }return 1;
}
static inline void tr4_pose_float(const Tr4PoseMatrix *pose,float out[16]){
 memset(out,0,16*sizeof *out);for(int row=0;row<3;row++)for(int col=0;col<4;col++)out[col*4+row]=pose->m[row*4+col]/16384.f;out[15]=1;
}
#endif
