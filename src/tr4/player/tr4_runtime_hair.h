/* HairControl 41fe50, young and adult Lara. Body frame selection and
   transform arithmetic use the same original tables as gameplay collision. */
#include "tr4_game_hair.h"
int tr4g_hair_step(Tr4GWorld *w,const Tr4GPlayer *p,const Tr4HairData *d,Tr4Hair hair[2],int tail){
 int16_t cut_frame[39]={0};Tr4GPlayer cut_player;
 const int16_t *frame=collision_frame(w,p),*end=w->frames+w->nf;
 if(w->cut&&w->cut->phase>=2){
  const Tr4GCutClip *clip=&w->cut->clip;const Tr4GCutTrack *track=&clip->actors[0];
  if(track->count!=16)return 0;
  /* 46b220 supplies HairControl with the same packed frame as the cut actor. */
  for(int a=0;a<3;a++)cut_frame[6+a]=(int16_t)(3*track->nodes[0].value[a]);
  for(int j=0;j<15;j++){const int16_t *v=track->nodes[j+1].value;uint32_t packed=((uint32_t)v[0]<<20)|((uint32_t)v[1]<<10)|(uint32_t)v[2];cut_frame[9+j*2]=(int16_t)(packed>>16);cut_frame[10+j*2]=(int16_t)packed;}
  cut_player=*p;cut_player.x=clip->origin[0];cut_player.y=clip->origin[1];cut_player.z=clip->origin[2];cut_player.yaw=cut_player.pitch=cut_player.roll=0;p=&cut_player;
  frame=cut_frame;end=cut_frame+39;
 }
 if(!frame)return 0;
 const int16_t *words=frame+9;FixedMatrix m=identity(),stack[15],poses[15];int depth=0;
 rotate(w,&m,p->yaw,1);rotate(w,&m,p->pitch,0);rotate(w,&m,p->roll,2);
 for(int a=0;a<3;a++)m.m[a*4+3]=(int32_t)((uint32_t)(a==0?p->x:a==1?p->y:p->z)<<14);
 translate(&m,frame[6],frame[7],frame[8]);
 for(int i=0;i<15;i++){
  if(i){const int32_t *b=w->bones[i-1];if(b[0]&1){if(!depth)return 0;m=stack[--depth];}if(b[0]&2){if(depth>=15)return 0;stack[depth++]=m;}translate(&m,b[1],b[2],b[3]);}
  int angles[3];if(!tr4g_decode_rotation(&words,end,angles))return 0;
  rotate(w,&m,angles[1],1);rotate(w,&m,angles[0],0);rotate(w,&m,angles[2],2);poses[i]=m;
 }
 int spheres[5][4];const int joints[5]={0,7,14,8,11};
 for(int i=0;i<5;i++){m=poses[joints[i]];translate(&m,d->spheres[i][0],d->spheres[i][1],d->spheres[i][2]);for(int a=0;a<3;a++)spheres[i][a]=m.m[a*4+3]>>14;spheres[i][3]=d->spheres[i][3];if(i>=3)spheres[i][3]=spheres[i][3]*3/2;}
 if(w->level_flags&1){
  spheres[1][3]-=(spheres[1][3]>>3)+(spheres[1][3]>>2);
  for(int a=0;a<3;a++)spheres[1][a]=(spheres[1][a]+spheres[2][a])>>1;
 }
 Tr4Hair *h=hair+tail;Tr4Geometry trig={0};memcpy(trig.trig,w->trig,sizeof trig.trig);
 m=poses[14];if(w->level_flags&1)translate(&m,tail?44:-52,-48,-50);else translate(&m,-4,-4,-48);for(int a=0;a<3;a++)h->points[0].p[a]=m.m[a*4+3]>>14;
 if(h->first){for(int i=1;i<7;i++)tr4_hair_link(&trig,h,i,d->bones[i-1]);h->first=0;h->wind=0;h->angle=h->target=2048;return 1;}
 /* Wind and random state are global across both original HairControl calls. */
 if(tail){h->wind=hair[0].wind;h->angle=hair[0].angle;h->target=hair[0].target;}
 h->wind+=(tr4_hair_random(&w->tutorial.random)&7)-3;if(h->wind<=-2)h->wind++;else if(h->wind>=9)h->wind--;
 h->target=(h->target+(tr4_hair_random(&w->tutorial.random)&63)*2-64)&8190;
 if(h->target<1024)h->target=2048-h->target;else if(h->target>3072)h->target=6144-h->target;
 h->angle=(h->angle+((h->target-h->angle)>>3))&8190;
 int wind_x=w->trig[h->angle]*h->wind>>12,wind_z=w->trig[h->angle+1]*h->wind>>12;
 int water=tr4g_water_height(w,p->room,p->x+(frame[0]+frame[1])/2,p->z+(frame[4]+frame[5])/2),room=p->room;
 for(int i=1;i<7;i++){
  Tr4HairPoint *point=h->points+i;int old[3];memcpy(old,point->p,12);
  Tr4GQuery q=tr4g_query(w,room,old[0],old[1],old[2]);if(q.valid)room=q.room;
  for(int a=0;a<3;a++)point->p[a]+=point->velocity[a]*3/4;
  if(!p->water_status&&(w->rooms[room].flags&32)){point->p[0]+=wind_x;point->p[2]+=wind_z;}
  if(!p->water_status){point->p[1]+=10;if(water!=TR_NO_HEIGHT&&point->p[1]>water)point->p[1]=water;else if(q.valid&&point->p[1]>q.floor){point->p[0]=old[0];point->p[2]=old[2];}}
  else if(p->water_status==1||p->water_status==2||p->water_status==4){if(point->p[1]<water)point->p[1]=water;else if(q.valid&&point->p[1]>q.floor)point->p[1]=q.floor;}
  for(int s=0;s<5;s++){int delta[3],square=0;for(int a=0;a<3;a++){delta[a]=point->p[a]-spheres[s][a];square+=delta[a]*delta[a];}int radius=spheres[s][3];if(square<radius*radius){int distance=(int)sqrt(square);if(!distance)distance=1;for(int a=0;a<3;a++)point->p[a]=spheres[s][a]+delta[a]*radius/distance;}}
  int dx=point->p[0]-h->points[i-1].p[0],dy=point->p[1]-h->points[i-1].p[1],dz=point->p[2]-h->points[i-1].p[2];
  h->points[i-1].yaw=(int16_t)tr4_hair_angle(d,dz,dx);h->points[i-1].pitch=(int16_t)-tr4_hair_angle(d,(int)sqrt((double)dx*dx+(double)dz*dz),dy);
  tr4_hair_link(&trig,h,i,d->bones[i==6?4:i-1]);for(int a=0;a<3;a++)point->velocity[a]=point->p[a]-old[a];
 }
 if(tail){hair[0].wind=h->wind;hair[0].angle=h->angle;hair[0].target=h->target;}
 return 1;
}
