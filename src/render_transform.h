#ifndef TOMB_RENDER_TRANSFORM_H
#define TOMB_RENDER_TRANSFORM_H

/* Compose in double precision before handing a small camera-relative
   translation to GL. Multiplying large world translations inside GL loses
   precision differently for room vertices and local model vertices. */
static void tomb_render_view_origin(const double view[16],double x,double y,double z,double out[16]){
    for(int i=0;i<16;i++)out[i]=view[i];
    for(int i=0;i<3;i++)out[12+i]=view[i]*x+view[4+i]*y+view[8+i]*z+view[12+i];
}
static void tomb_render_view_pose(const double view[16],const float pose[16],double out[16]){
    for(int col=0;col<4;col++)for(int row=0;row<4;row++){
        double sum=0;for(int k=0;k<4;k++)sum+=view[k*4+row]*(double)pose[col*4+k];
        out[col*4+row]=sum;
    }
}
#endif
