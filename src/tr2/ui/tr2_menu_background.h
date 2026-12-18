/* Tomb2.exe 4442c0: radial corner modulation used by the 8x6 tile grid. */
#include <math.h>
#include "../runtime/tr2_runtime.h"
static int inventory_background_shade(int x,int y,int w,int h){
 double dx=(double)(x-w/2)/w,dy=(double)(y-h/2)/h;
 int shade=256-(int)(sqrt(dx*dx+dy*dy)*300);
 return shade<0?0:shade>255?255:shade;
}

/* SLUS_004.37 67754..678fc: object 223's 13 rows of 9 vertices.
   The original updates three phases per inventory frame. Interpolate their
   results for presentation without changing the 30 Hz animation speed. */
typedef struct {double x,y,shade;} Tr2BackgroundVertex;
static Tr2BackgroundVertex inventory_ps1_vertex(int row,int col,unsigned tick){
 unsigned a=(unsigned)(row*0x1822+col*0x1422)-tick*0x200;
 unsigned b=(unsigned)(row*0x3000+col*0x33e7)-tick*0x267;
 unsigned c=b+0x4000;
 int edge=row<12-row?row:12-row;
 if(col<edge)edge=col;if(8-col<edge)edge=8-col;if(edge>2)edge=2;
 int shade=16*edge+32+tr2_asr(tr2_sin((int16_t)a)*16,14)+tr2_asr(tr2_sin((int16_t)b)*16,14);
 int x=12288-col*3072+tr2_asr(tr2_sin((int16_t)c)*320,14);
 int z=18432-row*3072+tr2_asr(tr2_cos((int16_t)c)*320,14);
 /* 32ff4 background transform, verified by executing the original matrix
    routines: rows (0,0,-16384),(-16384,101,0),(101,16384,0), Z=12800.
    Original 80-degree inventory FOV, 384x240 viewport. */
 int focal=192*tr2_cos(7280)/tr2_sin(7280);
 double depth=12800+x*(101.0/16384);
 Tr2BackgroundVertex v={(192-z*focal/depth)*(640.0/384),
                       (120-x*focal/depth)*2,shade/128.0};
 return v;
}
static Tr2BackgroundVertex inventory_ps1_present_vertex(int row,int col,double ticks){
 unsigned tick=(unsigned)floor(ticks);double f=ticks-tick;
 Tr2BackgroundVertex a=inventory_ps1_vertex(row,col,tick),b=inventory_ps1_vertex(row,col,tick+1);
 a.x+=(b.x-a.x)*f;a.y+=(b.y-a.y)*f;a.shade+=(b.shade-a.shade)*f;return a;
}
