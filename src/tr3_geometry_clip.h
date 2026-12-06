#ifndef TR3_GEOMETRY_CLIP_H
#define TR3_GEOMETRY_CLIP_H
/* PC 4758a7..4758b4 -> 4021a0: near=20, far=20480 at default distance.
   48dbb2/48dbd2 and 48d895/48d8cc clamp submitted vertex depth, while
   screen coordinates and reciprocal W retain the actual camera depth. */
enum {TR3_GEOMETRY_NEAR=20,TR3_GEOMETRY_FAR=20480};
/* D3DTLVERTEX depth uses the real reciprocal W (40590e), not the clamped
   sorting depth. 4020d0 maps near/far to .005/.995, leaving room beyond far. */
static double tr3_geometry_depth_limit(void){return .005+.99*TR3_GEOMETRY_FAR/(TR3_GEOMETRY_FAR-TR3_GEOMETRY_NEAR);}
static inline double tr3_geometry_depth(double depth){return tr3_geometry_depth_limit()-.99*TR3_GEOMETRY_FAR*TR3_GEOMETRY_NEAR/((TR3_GEOMETRY_FAR-TR3_GEOMETRY_NEAR)*depth);}
/* 405a80 (triangles), 4070e0 / 408de0 (quads): outdoors reject a wholly
   far face below the sky screen cutoff. 401dd1 resets that cutoff to zero
   before sky polygon submission. Sky category 1 bypasses this rejection. */
static int tr3_geometry_far_face(const double p[4][3],int count,int outside,int sky,double focal,int height){
 if(!outside || sky)return 0;
 for(int i=0;i<count;i++)if(-p[i][2]<TR3_GEOMETRY_FAR || height*.5-p[i][1]*focal/-p[i][2]<=0)return 0;
 return 1;
}
#endif
