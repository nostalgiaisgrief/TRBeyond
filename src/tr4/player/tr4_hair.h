#ifndef TR4_HAIR_H
#define TR4_HAIR_H
#include "../ui/tr4_title_pose.h"
#include <math.h>
#pragma pack(push,1)
typedef struct {int32_t p[3];int16_t pitch,yaw,roll;int32_t velocity[3];} Tr4HairPoint;
#pragma pack(pop)
typedef struct {Tr4HairPoint points[7];int first,wind,angle,target;} Tr4Hair;
typedef struct {int32_t bones[7][3],spheres[5][4],octants[8];int16_t atan[2049];} Tr4HairData;
_Static_assert(sizeof(Tr4HairPoint)==30,"Original braid point");
static inline int tr4_hair_angle(const Tr4HairData *d,int z,int x){
 if(!z&&!x)return 0;unsigned octant=0;if(z<0){octant=4;z=-z;}if(x<0){octant+=2;x=-x;}if(x>z){int t=x;x=z;z=t;octant++;}
 while(x!=(int16_t)x){x>>=1;z>>=1;}
 int angle=d->atan[(x<<11)/z]+d->octants[octant];return angle<0?-angle:angle;
}
static inline void tr4_hair_reset(Tr4Hair *h,const Tr4HairData *d){
 h->first=1;for(int i=0;i<6;i++){memcpy(h->points[i].p,d->bones[i+1],12);h->points[i].pitch=-16384;h->points[i].yaw=h->points[i].roll=0;memset(h->points[i].velocity,0,12);}
}
static inline int tr4_hair_ring_rotation(const Tr4Hair *h,int connector,int camera){
 int reference=connector?h->points[connector-1].yaw:32768-camera,next=(uint16_t)h->points[connector+1].yaw,rotation=0;
 int delta=abs((reference&65535)-next);
 while(delta>8192&&delta<57344){reference+=16384;rotation++;delta=abs((reference&65535)-next);}
 return rotation;
}
static inline void tr4_hair_link(const Tr4Geometry *w,Tr4Hair *h,int i,const int32_t bone[3]){
 Tr4PoseMatrix m={{16384,0,0,0,0,16384,0,0,0,0,16384,0}};
 for(int a=0;a<3;a++)m.m[a*4+3]=(int32_t)((uint32_t)h->points[i-1].p[a]<<14);
 tr4_pose_rotate(w,&m,h->points[i-1].yaw,1);tr4_pose_rotate(w,&m,h->points[i-1].pitch,0);tr4_pose_translate(&m,bone[0],bone[1],bone[2]);
 for(int a=0;a<3;a++)h->points[i].p[a]=m.m[a*4+3]>>14;
}
static inline void tr4_hair_point(const Tr4PoseMatrix *pose,const int32_t local[3],const int32_t origin[3],int out[3]){
 Tr4PoseMatrix m=*pose;for(int a=0;a<3;a++)m.m[a*4+3]=(int32_t)((uint32_t)m.m[a*4+3]+((uint32_t)origin[a]<<14));
 tr4_pose_translate(&m,local[0],local[1],local[2]);for(int a=0;a<3;a++)out[a]=m.m[a*4+3]>>14;
}
static inline unsigned tr4_hair_random(uint32_t *random){*random=*random*0x41c64e6du+12345;return (*random>>10)&32767;}
static inline void tr4_hair_tick(Tr4Hair *h,const Tr4HairData *d,const Tr4Geometry *w,const Tr4PoseMatrix pose[32],const int32_t origin[3],int room,uint32_t *random){
 const int joints[5]={0,7,14,8,11};int spheres[5][4];
 for(int i=0;i<5;i++){tr4_hair_point(pose+joints[i],d->spheres[i],origin,spheres[i]);spheres[i][3]=d->spheres[i][3];if(i>=3)spheres[i][3]=spheres[i][3]*3/2;}
 const int32_t root[3]={-4,-4,-48};tr4_hair_point(pose+14,root,origin,h->points[0].p);
 if(h->first){for(int i=1;i<7;i++)tr4_hair_link(w,h,i,d->bones[i-1]);h->first=0;h->wind=0;h->angle=h->target=2048;return;}
 h->wind+=(tr4_hair_random(random)&7)-3;if(h->wind<=-2)h->wind++;else if(h->wind>=9)h->wind--;
 h->target=(h->target+(tr4_hair_random(random)&63)*2-64)&8190;
 if(h->target<1024)h->target=2048-h->target;else if(h->target>3072)h->target=6144-h->target;
 h->angle=(h->angle+((h->target-h->angle)>>3))&8190;
 /* TITLE cutscene braid rooms are dry and have no outdoor wind flag. */
 for(int i=1;i<7;i++){
  Tr4HairPoint *p=h->points+i;int old[3];memcpy(old,p->p,12);
  Tr4GeoQuery q=tr4_geo_query(w,room,old[0],old[1],old[2]);if(q.valid)room=q.room;
  for(int a=0;a<3;a++)p->p[a]+=p->velocity[a]*3/4;
  p->p[1]+=10;if(q.valid&&p->p[1]>q.floor){p->p[0]=old[0];p->p[2]=old[2];}
  for(int s=0;s<5;s++){
   int delta[3],square=0;for(int a=0;a<3;a++){delta[a]=p->p[a]-spheres[s][a];square+=delta[a]*delta[a];}
   int radius=spheres[s][3];if(square<radius*radius){int distance=square>0?(int)sqrt(square):1;if(!distance)distance=1;for(int a=0;a<3;a++)p->p[a]=spheres[s][a]+delta[a]*radius/distance;}
  }
  int dx=p->p[0]-h->points[i-1].p[0],dy=p->p[1]-h->points[i-1].p[1],dz=p->p[2]-h->points[i-1].p[2];
  h->points[i-1].yaw=(int16_t)tr4_hair_angle(d,dz,dx);h->points[i-1].pitch=(int16_t)-tr4_hair_angle(d,(int)sqrt((double)dx*dx+(double)dz*dz),dy);
  tr4_hair_link(w,h,i,d->bones[i==6?4:i-1]);for(int a=0;a<3;a++)p->velocity[a]=p->p[a]-old[a];
 }
}
#endif
