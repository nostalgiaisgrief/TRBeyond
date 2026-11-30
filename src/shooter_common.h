#ifndef TOMB_SHOOTER_COMMON_H
#define TOMB_SHOOTER_COMMON_H
/* Shared TPS behaviour extracted from TR1B. Adapters provide game data only. */
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#define TPS_TAU 6.283185307179586
static inline int tps_word(int n){return (int16_t)(uint16_t)n;}
static inline int tps_clamp(int n,int lo,int hi){return n<lo?lo:n>hi?hi:n;}
static inline int tps_turn(int from,int to,int rate){return tps_word(from+tps_clamp(tps_word(to-from),-rate,rate));}
static inline const char *tps_mode_label(int mode){static const char *const names[]={"OG","TPS","FPS","VR"};return mode>=0 && mode<4?names[mode]:"";}
typedef struct {int32_t x,y,z;int room;} TpsPoint;
typedef struct {
 void *context;
 int (*clear)(void *,TpsPoint *);
 int (*heights)(void *,TpsPoint *,int *,int *);
 int (*room)(void *,TpsPoint *);
 double (*boxes)(void *,TpsPoint,const double *,double);
} TpsGeometry;
static inline TpsPoint tps_ray_point(TpsPoint from,const double *d,double t,int room){return (TpsPoint){(int32_t)floor(from.x+d[0]*t),(int32_t)floor(from.y+d[1]*t),(int32_t)floor(from.z+d[2]*t),room};}
static inline double tps_box_ray(TpsPoint from,const double *dir,int32_t x,int32_t y,int32_t z,int yaw,const int *bounds,double limit){
 double angle=yaw*TPS_TAU/65536,si=sin(angle),co=cos(angle),dx=from.x-x,dz=from.z-z;
 double o[3]={dx*co-dz*si,from.y-y,dx*si+dz*co},d[3]={dir[0]*co-dir[2]*si,dir[1],dir[0]*si+dir[2]*co},lo=0,hi=limit;
 for(int j=0;j<3;j++){if(fabs(d[j])<1e-9){if(o[j]<bounds[j*2] || o[j]>bounds[j*2+1])return limit;}
 else{double a=(bounds[j*2]-o[j])/d[j],b=(bounds[j*2+1]-o[j])/d[j];if(a>b){double t=a;a=b;b=t;}if(a>lo)lo=a;if(b<hi)hi=b;if(lo>hi)return limit;}}
 return lo;
}
static inline void tps_world_ray(const TpsGeometry *g,TpsPoint from,TpsPoint *to){
 double delta[3]={to->x-from.x,to->y-from.y,to->z-from.z},distance=sqrt(delta[0]*delta[0]+delta[1]*delta[1]+delta[2]*delta[2]);if(distance<1)return;
 double d[3]={delta[0]/distance,delta[1]/distance,delta[2]/distance};TpsPoint clear=from;
 if(!g->clear(g->context,&clear)){*to=from;return;}
 for(double lo=0;lo<distance;){double hi=fmin(lo+8,distance);TpsPoint next=tps_ray_point(from,d,hi,clear.room);
  if(!g->clear(g->context,&next)){while(hi-lo>.125){double mid=(hi+lo)*.5;next=tps_ray_point(from,d,mid,clear.room);if(g->clear(g->context,&next)){lo=mid;clear=next;}else hi=mid;}*to=tps_ray_point(from,d,hi,clear.room);break;}
  clear=next;to->room=clear.room;lo=hi;
 }
 double dx=to->x-from.x,dy=to->y-from.y,dz=to->z-from.z,len=sqrt(dx*dx+dy*dy+dz*dz);if(len<1)return;
 double direction[3]={dx/len,dy/len,dz/len},best=g->boxes?g->boxes(g->context,from,direction,len):len;
 if(best<len){to->x=from.x+(int32_t)(direction[0]*best);to->y=from.y+(int32_t)(direction[1]*best);to->z=from.z+(int32_t)(direction[2]*best);to->room=from.room;g->room(g->context,to);}
}
static inline void tps_view(const TpsGeometry *g,const double *pos,const double *actor,int actor_room,int actor_yaw,int state,int water,int yaw,int pitch,double *eye,double *target,int *room){
 double y=yaw*TPS_TAU/65536,p=pitch*TPS_TAU/65536,d[3]={sin(y)*cos(p),-sin(p),cos(y)*cos(p)};
 TpsPoint pivot={(int32_t)pos[0],(int32_t)pos[1]-(water?220:850),(int32_t)pos[2],actor_room};
 if(state==19 || state==54 || state==55){double a=actor_yaw*TPS_TAU/65536;TpsPoint outside={(int32_t)actor[0]-(int32_t)(128*sin(a)),pivot.y,(int32_t)actor[2]-(int32_t)(128*cos(a)),actor_room};if(g->clear(g->context,&outside))pivot.room=outside.room;}
 int floor_height,ceiling;TpsPoint query=pivot;
 if(g->heights(g->context,&query,&floor_height,&ceiling) && floor_height!=-32512 && ceiling!=-32512 && floor_height>ceiling){int margin=(floor_height-ceiling)/2;if(margin>48)margin=48;pivot.y=tps_clamp(pivot.y,ceiling+margin,floor_height-margin);pivot.room=query.room;g->room(g->context,&pivot);}
 TpsPoint desired={pivot.x-(int32_t)(d[0]*1350),pivot.y-(int32_t)(d[1]*1350),pivot.z-(int32_t)(d[2]*1350),pivot.room};tps_world_ray(g,pivot,&desired);
 double delta[3]={desired.x-pivot.x,desired.y-pivot.y,desired.z-pivot.z},len=sqrt(delta[0]*delta[0]+delta[1]*delta[1]+delta[2]*delta[2]),scale=len>64?(len-48)/len:0;
 eye[0]=pivot.x+delta[0]*scale;eye[1]=pivot.y+delta[1]*scale;eye[2]=pivot.z+delta[2]*scale;
 for(int j=0;j<3;j++)target[j]=eye[j]+d[j]*4096;
 double travel[3]={eye[0]-pivot.x,eye[1]-pivot.y,eye[2]-pivot.z};int steps=(int)ceil(sqrt(travel[0]*travel[0]+travel[1]*travel[1]+travel[2]*travel[2])/8);if(steps<1)steps=1;*room=pivot.room;
 for(int step=0;step<=steps;step++){double t=(double)step/steps;TpsPoint point={(int32_t)floor(pivot.x+travel[0]*t),(int32_t)floor(pivot.y+travel[1]*t),(int32_t)floor(pivot.z+travel[2]*t),*room};if(g->room(g->context,&point))*room=point.room;}
}
static inline int tps_arm_lock(int arm,int rifle,int harpoon,int yaw,int pitch){return rifle?abs(yaw)<=14560 && abs(pitch)<=(harpoon?13650:11830):yaw>=-(arm?10920:30940) && yaw<=(arm?30940:10920) && abs(pitch)<=14560;}
/* Animation/state numbers in this core are the common Lara action vocabulary.
   Game-specific actions are intercepted by adapters before entering it. */
typedef struct {int animation,frame,current,goal,flags,yaw,pitch,speed,fall_speed,move_angle,water;int changed;} TpsMotion;
typedef struct {int yaw,pitch,aim,drawn,locked,jump,pressed,slope_jump,analog;double x,z;} TpsInput;
typedef void (*TpsAnimation)(void *,TpsMotion *,int);
static inline uint32_t tps_motion(TpsMotion *a,const TpsInput *s,uint32_t raw,TpsAnimation anim,void *ctx){
 uint32_t out=raw&(64|128|4096);if(s->aim)out&=~64u;
 int x=((raw&8)!=0)-((raw&4)!=0),z=((raw&1)!=0)-((raw&2)!=0),moving=x||z;
 double sx=s->analog?s->x:x,sz=s->analog?s->z:z;
 if(s->analog){moving=sx!=0 || sz!=0;if(!x && !z){x=(sx>0)-(sx<0);z=(sz>0)-(sz<0);}}
 int heading=tps_word(s->yaw+(int)lround(atan2(sx,sz)*65536/TPS_TAU));
 if(a->animation==24 && !(a->flags&8))return 0;
 if(a->current==24 || a->current==32)return out|(s->jump?16:0);
 if(a->water){if(a->current==39 || a->current==40 || a->current==55)return out;
  if(a->water==1){if(a->current==35 || ((out&64) && !moving && !s->jump))return out;
   double p=s->pitch*TPS_TAU/65536,f=sz*cos(p);if(moving)heading=tps_word(s->yaw+(int)(atan2(sx,f)*65536/TPS_TAU));
   int tilt=s->jump?14560:(int)(atan2(sz*sin(p),sqrt(sx*sx+f*f))*65536/TPS_TAU);
   if(moving)a->yaw=tps_turn(a->yaw,heading,8192);if(moving || s->jump){a->pitch=tps_turn(a->pitch,tilt,2730);out|=16;}
  }else{if(moving){a->yaw=tps_turn(a->yaw,heading,8192);out|=1;}if(z>0 && s->pitch< -5000 && !s->jump){anim(ctx,a,119);a->goal=17;a->water=1;a->pitch=-8190;a->fall_speed=80;out|=16;}}
  return out;
 }
 if(moving && (a->flags&8) && a->current==3 && a->speed>0 && !s->slope_jump){double lateral=sin(tps_word(heading-a->yaw)*TPS_TAU/65536),scale=s->analog?fmin(1,hypot(sx,sz)):1;a->yaw=tps_word(a->yaw+(int)lround(lateral*scale*(65536.0/240)));a->move_angle=a->yaw;}
 if(!s->slope_jump && !moving && (a->flags&8) && (a->current==3 || a->current==11 || (a->current>=25 && a->current<=27)))a->speed=a->current==11 && a->speed>0?(a->speed>6?a->speed-4:2):(a->speed>4?a->speed-4:0);
 int locomotion=(a->animation>=0 && a->animation<=10) || a->animation==20 || a->animation==21 || (a->animation>=38 && a->animation<=41) || (a->animation>=55 && a->animation<=62) || (a->animation>=88 && a->animation<=90);
 int ground=!(a->flags&8) && (locomotion || a->animation==11 || a->animation==103 || a->animation==82 || a->animation==99);
 if(ground){int backward=s->analog?sz<0 && -sz>=fabs(sx):z<0 && !x,retreat=backward && !s->locked && (s->aim || s->drawn);
  int forward_gait=a->animation==0 || a->animation==1 || (a->animation>=55 && a->animation<=60),stop=a->animation==2 || a->animation==3 || a->animation==8 || a->animation==10;
  if(moving){int target=retreat?tps_word(heading+32768):heading;if(!s->locked && (s->aim || s->drawn))a->yaw=tps_word(a->yaw+tps_clamp(tps_word(target-s->yaw)-tps_word(a->yaw-s->yaw),-8192,8192));else a->yaw=tps_turn(a->yaw,target,8192);}
  else if(!(forward_gait || stop)){if(s->aim || s->drawn)a->yaw=tps_turn(a->yaw,s->yaw,8192);else{int diff=tps_word(s->yaw-a->yaw);if(abs(diff)>16016)a->yaw=tps_turn(a->yaw,tps_word(s->yaw+(diff>0?-16016:16016)),4096);}}
  if(moving && s->pressed && (raw&128) && !s->drawn && !s->aim){a->yaw=heading;anim(ctx,a,157);a->flags|=8;a->fall_speed=-100;a->speed=75;a->move_angle=a->yaw;return out&~128u;}
  if(moving && s->pressed){int index=77,offset=0,sideways=s->locked && s->analog && fabs(sx)>fabs(sz);
   if(s->drawn && (backward || sideways || !x || !z)){if(backward){index=75;offset=-32768;}else if(x){index=x<0?79:81;offset=x<0?-16384:16384;}}
   a->yaw=offset?s->yaw:heading;anim(ctx,a,index);a->flags|=8;a->fall_speed=-100;a->speed=85;if(offset && s->analog)a->yaw=tps_word(heading-offset);a->move_angle=tps_word(a->yaw+offset);return out&~128u;
  }
  if(moving){int index=(raw&128)?1:0,state=retreat?((raw&128)?16:5):index==1?0:1;if(a->current!=state || (retreat && a->animation!=index) || (a->goal==2 && a->animation!=index) || !locomotion)anim(ctx,a,index);if(retreat)a->current=a->goal=state;out|=retreat?2:1;}
  else{int reverse=(a->current==5 && a->animation==0) || (a->current==16 && a->animation==1);if(locomotion && (s->pressed || reverse))anim(ctx,a,11);if(s->pressed)out|=16;}
  a->move_angle=tps_word(a->yaw+(retreat?32768:0));
 }else if(a->current==10 || a->current==30 || a->current==31 || (a->current>=36 && a->current<=38))out|=raw&15;
 else if(a->current==15 && s->jump)out|=16;
 if(a->flags&8)out&=~128u;return out;
}
#endif
