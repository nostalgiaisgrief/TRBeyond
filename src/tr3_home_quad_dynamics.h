#ifndef TR3_HOME_QUAD_DYNAMICS_H
#define TR3_HOME_QUAD_DYNAMICS_H
#include "tr3_quad.h"
#include "tr3_home_vehicle_terrain.h"
static int creature_bounds(const Tr3Home *h,const Tr3HomeItem *p,int radius);
static int winston_blood(Tr3Spark out[13],uint32_t *random,const int point[3],int yaw);
/* QuadBikeBaddieCollision 45ffb0. Room-list order also determines blood RNG. */
static void quad_contacts(const Tr3Home *h,const Tr3VehiclePose *v){
 HomeWorld *w=h->level->home_world;if(!w || w->course.vehicle<0 || (unsigned)v->room>=h->level->room_count)return;
 Tr3HomeItem *bike=w->items+w->course.vehicle;if(bike->flags&0x100)return;Tr3Home probe=*h;probe.x=v->x;probe.y=v->y;probe.z=v->z;probe.yaw=v->yaw;probe.animation=bike->animation;probe.frame=bike->frame;
 const Tr3Room *room=h->level->rooms+v->room;
 for(unsigned ri=0;ri<=room->portals.count;ri++){
  int number=ri?tr3_u16(room->portals.data+(ri-1)*32):v->room;
  for(unsigned before=UINT32_MAX;;){
   Tr3HomeItem *p=NULL;for(int n=0;n<HOME_CREATURES;n++){int i=w->creatures[n].index;if(i<0)continue;Tr3HomeItem *q=w->items+i;if(q->room==number && q->room_order<before && (!p || q->room_order>p->room_order))p=q;}
   if(!p)break;before=p->room_order;
   if(p->status==3 || p->status==2 || abs(v->x-p->x)>=2048 || abs(v->y-p->y)>=2048 || abs(v->z-p->z)>=2048 || !creature_bounds(&probe,p,500))continue;
   for(int j=0;j<3;j++){
    int point[3];point[2]=p->z+256-((tr3_nav_random(&w->control_random)*512)>>15);point[1]=v->y-((tr3_nav_random(&w->control_random)*512)>>15);point[0]=p->x+256-((tr3_nav_random(&w->control_random)*512)>>15);
    Tr3Spark sparks[13];int count=winston_blood(sparks,&w->control_random,point,v->yaw);if(h->spark_sink)h->spark_sink(h->sound_user,sparks,count);
   }
   p->health=0;
  }
 }
}
/* DoShift 413900 and GetCollisionAnim 4601a0, owned PC executable. */
static int quad_shift(const Tr3Home *h,Tr3VehiclePose *p,const int now[3],const int old[3]){
    int nx=now[0]>>10,nz=now[2]>>10,ox=old[0]>>10,oz=old[2]>>10,fx=now[0]&1023,fz=now[2]&1023;
    if(nx==ox){
        if(nz==oz){p->x+=old[0]-now[0];p->z+=old[2]-now[2];return 0;}
        if(nz>oz){p->z-=fz+1;return now[0]-p->x;}
        p->z+=1024-fz;return p->x-now[0];
    }
    if(nz==oz){
        if(nx>ox){p->x-=fx+1;return p->z-now[2];}
        p->x+=1024-fx;return now[2]-p->z;
    }
    Tr3Home probe=*h;probe.room=p->room;int dx=0,dz=0;
    if(actor_sector(&probe,old[0],now[1],now[2]).floor<old[1]-256)dz=(now[2]>old[2]?-1:1024)-fz;
    if(actor_sector(&probe,now[0],now[1],old[2]).floor<old[1]-256)dx=(now[0]>old[0]?-1:1024)-fx;
    if(dx && dz){p->x+=dx;p->z+=dz;return 0;}
    if(dz){p->z+=dz;return dz>0?p->x-now[0]:now[0]-p->x;}
    if(dx){p->x+=dx;return dx>0?now[2]-p->z:p->z-now[2];}
    p->x+=old[0]-now[0];p->z+=old[2]-now[2];return 0;
}
static int quad_hit(const Tr3VehiclePose *p,int x,int z){
    int dx=p->x-x,dz=p->z-z;if(!dx && !dz)return 0;
    int s=sine(p->yaw),c=sine(p->yaw+16384),front=(c*dz+s*dx)>>14,side=(c*dx-s*dz)>>14;
    return abs(front)>abs(side)?13+(front>0):11+(side<=0);
}
/* Terrain portion of QuadBikeDynamics 45f780. Object contacts are a separate
   original service (45ffb0); its live-world bridge follows this operation. */
static int quad_dynamics(const Tr3Home *h,Tr3VehiclePose *p,Tr3Quad *q,unsigned keys,int speed,int floor,int *sliding,int *damage){
    static const int forward[]={550,275,0,-275,-550,550,275,0,-275,-550};
    int old[10][3],start[3]={p->x,p->y,p->z};*sliding=*damage=0;
    for(int i=0;i<10;i++){int f=tr3_quad_height(h,p,forward[i],i<5?-260:260,old[i]);if(old[i][1]>f)old[i][1]=f;}
    if(p->y>floor-256){
        if(q->turn< -364)q->turn+=364;else if(q->turn>364)q->turn-=364;else q->turn=0;
        p->yaw=(int16_t)(p->yaw+q->turn+q->unused32);
        int step=546-(q->velocity>>8),delta=(int16_t)(p->yaw-q->momentum_yaw);
        if(!(keys&64) && q->velocity>0)step+=(int16_t)step>>2;
        if(delta< -273){if(delta< -27300)q->momentum_yaw=(int16_t)(p->yaw+27300);else q->momentum_yaw=(int16_t)(q->momentum_yaw-step);}
        else if(delta>273){if(delta>27300)q->momentum_yaw=(int16_t)(p->yaw-27300);else q->momentum_yaw=(int16_t)(q->momentum_yaw+step);}
        else q->momentum_yaw=(int16_t)p->yaw;
    }else p->yaw=(int16_t)(p->yaw+q->turn+q->unused32);
    Tr3Home probe=*h;probe.room=p->room;
    int actual=speed;if(p->y>=actor_sector(&probe,p->x,p->y,p->z).floor)actual=(speed*sine(p->pitch+16384))>>14;
    p->x+=(actual*sine(q->momentum_yaw))>>14;p->z+=(actual*sine(q->momentum_yaw+16384))>>14;
    int slip=(100*sine(p->pitch))>>14;
    if(abs(slip)>50){*sliding=1;slip+=slip>0?-10:10;p->x-=(slip*sine(p->yaw))>>14;p->z-=(slip*sine(p->yaw+16384))>>14;}
    slip=(50*sine(p->roll))>>14;
    if(abs(slip)>25){*sliding=1;p->x+=(slip*sine(p->yaw+16384))>>14;p->z-=(slip*sine(p->yaw))>>14;}
    int moved_x=p->x,moved_z=p->z,turn=0;
    quad_contacts(h,p);
    for(int i=0;i<10;i++){
        int point[3],f=tr3_quad_height(h,p,forward[i],i<5?-260:260,point);
        if(f<old[i][1]-256){int angle=quad_shift(h,p,point,old[i]);
            if(i==0)turn=angle;
            else if((i==4 || i==5 || i==9) && (((int16_t)angle>0 && (int16_t)turn>=0) || ((int16_t)angle<0 && (int16_t)turn<=0)))turn+=angle;
        }
    }
    if(actor_sector(&probe,p->x,p->y,p->z).floor<p->y-256){int point[3]={p->x,p->y,p->z};quad_shift(h,p,point,start);}
    q->unused32=(int16_t)turn;int hit=quad_hit(p,moved_x,moved_z);
    if(hit){
        int velocity=(((p->x-start[0])*sine(q->momentum_yaw)+(p->z-start[2])*sine(q->momentum_yaw+16384))>>14)*256;
        if(q->velocity==0xa000 && velocity<0x9ff6)*damage=(0xa000-velocity)>>7;
        if(q->velocity>0 && velocity<q->velocity)q->velocity=velocity<0?0:velocity;
        else if(q->velocity<0 && velocity>q->velocity)q->velocity=velocity>0?0:velocity;
        if(q->velocity< -0x3000)q->velocity=-0x3000;
    }
    return hit;
}
#endif
