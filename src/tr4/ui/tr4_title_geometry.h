#ifndef TR4_TITLE_GEOMETRY_H
#define TR4_TITLE_GEOMETRY_H
#include <stdint.h>
#include <stdlib.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#define TR4_NO_HEIGHT (-32512)
/* Static title-room queries and chase-camera geometry. Ported from the abandoned
   project's reconstruction and checked against the authoritative executable.
   No gameplay object height callbacks are used by TITLE.TR4. */
typedef struct {uint16_t data,box;uint8_t pit;int8_t floor;uint8_t sky;int8_t ceiling;} Tr4GeoSector;
typedef struct {int32_t x,z,bottom,top,nx,nz;Tr4GeoSector *sectors;} Tr4GeoRoom;
typedef struct {Tr4GeoRoom *rooms;uint32_t nr;uint16_t *floor;uint32_t nfloor;int16_t trig[8192];int32_t start[5];int16_t low,high;} Tr4Geometry;
typedef struct {int room,sector,floor,ceiling,tilt_x,tilt_z,type,valid;} Tr4GeoQuery;
typedef struct {int x,y,z,room;} Tr4CameraPoint;
static inline void tr4_geo_close(Tr4Geometry *w){
 if(w->rooms)for(uint32_t i=0;i<w->nr;i++)free(w->rooms[i].sectors);
 free(w->rooms);free(w->floor);memset(w,0,sizeof *w);
}
static inline int tr4_geo_read(FILE *f,void *p,size_t n){return fread(p,1,n,f)==n;}
static inline int tr4_geo_load(Tr4Geometry *w,FILE *f){
 char magic[4];
 if(!f||!tr4_geo_read(f,magic,4)||memcmp(magic,"T4G1",4)||!tr4_geo_read(f,w->start,20)||!tr4_geo_read(f,&w->low,2)||!tr4_geo_read(f,&w->high,2)||!tr4_geo_read(f,&w->nr,4)||!w->nr||w->nr>1024)goto bad;
 w->rooms=calloc(w->nr,sizeof *w->rooms);if(!w->rooms)goto bad;
 for(uint32_t i=0;i<w->nr;i++){
  Tr4GeoRoom *r=w->rooms+i;
  if(!tr4_geo_read(f,r,24)||r->nx<3||r->nz<3||r->nx>256||r->nz>256)goto bad;
  size_t bytes=(size_t)r->nx*r->nz*8;r->sectors=malloc(bytes);
  if(!r->sectors||!tr4_geo_read(f,r->sectors,bytes))goto bad;
 }
 if(!tr4_geo_read(f,&w->nfloor,4)||w->nfloor>1000000)goto bad;
 w->floor=calloc(w->nfloor?w->nfloor:1,2);if(!w->floor||!tr4_geo_read(f,w->floor,w->nfloor*2)||!tr4_geo_read(f,w->trig,sizeof w->trig)||fgetc(f)!=EOF)goto bad;
 return 1;
bad:tr4_geo_close(w);return 0;
}
static inline int tr4_geo_sin(const Tr4Geometry *w,int a){return w->trig[((uint16_t)a>>3)&0x1ffe]*4;}
static inline int tr4_geo_cos(const Tr4Geometry *w,int a){return w->trig[(((uint16_t)a>>3)&0x1ffe)+1]*4;}
static inline int tr4_geo_mul_shift(int a,int b,int shift){return (int32_t)((uint32_t)a*(uint32_t)b)>>shift;}
static inline int tr4_geo_clamp(int a,int lo,int hi){return a<lo?lo:a>hi?hi:a;}
static inline int tr4_geo_floor_shape(int t){return t==2||t==7||t==8||(t>=11&&t<=14);}
static inline int tr4_geo_ceiling_shape(int t){return t==3||t==9||t==10||(t>=15&&t<=18);}
static inline uint16_t tr4_geo_word(const Tr4Geometry *w,unsigned i){return i<w->nfloor?w->floor[i]:0x8000;}
static inline unsigned tr4_geo_ceiling_index(const Tr4Geometry *w,const Tr4GeoSector *s){
 unsigned i=s->data;if(!i)return 0;uint16_t h=tr4_geo_word(w,i);
 if(tr4_geo_floor_shape(h&31)){if(h&0x8000)return 0;i+=2;}return i;
}
/* GetDoor 0x44bb20; floor/ceiling shape records precede horizontal portals. */
static inline int tr4_geo_door(const Tr4Geometry *w,const Tr4GeoSector *s){
 unsigned i=tr4_geo_ceiling_index(w,s);if(!i)return 255;uint16_t h=tr4_geo_word(w,i);
 if(tr4_geo_ceiling_shape(h&31)){if(h&0x8000)return 255;i+=2;h=tr4_geo_word(w,i);}
 return (h&31)==1?tr4_geo_word(w,i+1):255;
}
/* No-collision triangle tests 0x44c820, 0x44c8d0. */
static inline int tr4_geo_triangle_portal(const Tr4Geometry *w,const Tr4GeoSector *s,int x,int z,int ceiling){
 unsigned i=ceiling?tr4_geo_ceiling_index(w,s):s->data;if(!i)return 0;
 int t=(tr4_geo_word(w,i)&31)-(ceiling?4:0);x&=1023;z&=1023;
 if(t<11||t>14)return 0;
 int open=t==11?x<=1024-z:t==12?x>1024-z:t==13?x<=z:x>z;
 return open?-1:1;
}
static inline Tr4GeoSector *tr4_geo_sector_at(const Tr4Geometry *w,int room,int x,int z,int edge,int *index){
 if(room<0||(uint32_t)room>=w->nr)return NULL;
 Tr4GeoRoom *r=&w->rooms[room];int xi=(x-r->x)>>10,zi=(z-r->z)>>10;
 if(edge){if(zi<=0){zi=0;xi=tr4_geo_clamp(xi,1,r->nx-2);}else if(zi>=r->nz-1){zi=r->nz-1;xi=tr4_geo_clamp(xi,1,r->nx-2);}else xi=tr4_geo_clamp(xi,0,r->nx-1);}
 if(xi<0||xi>=r->nx||zi<0||zi>=r->nz)return NULL;
 *index=xi*r->nz+zi;return &r->sectors[*index];
}
static inline int tr4_geo_sign5(int v){v&=31;return (v&16)?v-32:v;}
static inline int tr4_geo_height_at(const Tr4Geometry *w,Tr4GeoSector *s,int x,int z,int ceiling,int *tx,int *tz,int *type){
 for(uint32_t guard=0;guard<w->nr;guard++){
  int dest=ceiling?s->sky:s->pit;
  if(dest==255||tr4_geo_triangle_portal(w,s,x,z,ceiling)==1)break;
  int index;Tr4GeoSector *next=tr4_geo_sector_at(w,dest,x,z,0,&index);if(!next)return TR4_NO_HEIGHT;s=next;
 }
 int h=(ceiling?s->ceiling:s->floor)*256;if(h==TR4_NO_HEIGHT)return h;
 unsigned i=ceiling?tr4_geo_ceiling_index(w,s):s->data;if(!i)return h;
 uint16_t header=tr4_geo_word(w,i);int t=header&31,v=tr4_geo_word(w,i+1),a=0,b=0,kind=0;
 if(!ceiling){
  if(t==2){a=(int8_t)(v>>8);b=(int8_t)v;kind=abs(a)>2||abs(b)>2?2:1;}
  else if(tr4_geo_floor_shape(t)){
   int c0=v&15,c1=(v>>4)&15,c2=(v>>8)&15,c3=(v>>12)&15;
   int first=(t==7||t==11||t==12)?(x&1023)<=1024-(z&1023):(x&1023)<=(z&1023);
   h+=tr4_geo_sign5(header>>(first?10:5))*256;
   if(t==7||t==11||t==12){if(first){a=c2-c1;b=c0-c1;}else{a=c3-c0;b=c3-c2;}}
   else {if(first){a=c2-c1;b=c3-c2;}else{a=c3-c0;b=c0-c1;}}
   kind=abs(a)>2||abs(b)>2?3:4;
  }
  h+=a<0?-((a*(z&1023))>>2):((a*((~z)&1023))>>2);
  h+=b<0?-((b*(x&1023))>>2):((b*((~x)&1023))>>2);
 }else{
  if(t==3){a=(int8_t)(v>>8);b=(int8_t)v;}
  else if(tr4_geo_ceiling_shape(t)){
   int c0=-(v&15),c1=-((v>>4)&15),c2=-((v>>8)&15),c3=-((v>>12)&15);
   int first=(t==9||t==15||t==16)?(x&1023)<=1024-(z&1023):(x&1023)<=(z&1023);
   h+=tr4_geo_sign5(header>>(first?10:5))*256;
   if(t==9||t==15||t==16){if(first){a=c2-c1;b=c3-c2;}else{a=c3-c0;b=c0-c1;}}
   else {if(first){a=c2-c1;b=c0-c1;}else{a=c3-c0;b=c3-c2;}}
  }
  h+=a<0?((a*(z&1023))>>2):-((a*((~z)&1023))>>2);
  h+=b>=0?-((b*(x&1023))>>2):((b*((~x)&1023))>>2);
 }
 if(tx)*tx=b;if(tz)*tz=a;if(type)*type=kind;return h;
}

static inline Tr4GeoQuery tr4_geo_query(const Tr4Geometry *w,int room,int x,int y,int z){
 Tr4GeoQuery q={room,-1,TR4_NO_HEIGHT,TR4_NO_HEIGHT,0,0,0,0};Tr4GeoSector *s=NULL;
 for(uint32_t guard=0;guard<w->nr;guard++){
  s=tr4_geo_sector_at(w,room,x,z,1,&q.sector);if(!s)return q;
  int next=tr4_geo_door(w,s);if(next==255)break;room=next;if(guard+1==w->nr)return q;
 }
 if(!s)return q;
 int down=y>=s->floor*256;
 for(uint32_t guard=0;guard<w->nr;guard++){
  int next=down?s->pit:s->sky;
  if(next==255||(!down&&y>=s->ceiling*256)||(down&&y<s->floor*256))break;
  int t=tr4_geo_triangle_portal(w,s,x,z,!down);if(t==1)break;
  if(t==-1&&(down?y<w->rooms[room].bottom:y>=w->rooms[room].top))break;
  Tr4GeoSector *ns=tr4_geo_sector_at(w,next,x,z,0,&q.sector);if(!ns)return q;room=next;s=ns;
 }
 q.room=room;q.floor=tr4_geo_height_at(w,s,x,z,0,&q.tilt_x,&q.tilt_z,&q.type);
 q.ceiling=tr4_geo_height_at(w,s,x,z,1,NULL,NULL,NULL);q.valid=q.floor!=TR4_NO_HEIGHT&&q.ceiling!=TR4_NO_HEIGHT;
 return q;
}
/* Root tomb4.exe: Camera LOS 4451c0, chase selection 4435e0.
   Gameplay-independent, integer world coordinates, one update per 30 Hz tick. */
static inline int tr4_geo_camera_los(const Tr4Geometry *w,const Tr4CameraPoint *start,Tr4CameraPoint *end,int push){
 int dx=(end->x-start->x)>>3,dy=(end->y-start->y)>>3,dz=(end->z-start->z)>>3;
 int x=start->x,y=start->y,z=start->z,room=start->room,lastroom=room,valid_seen=0,blocked=0,n;
 for(n=0;n<8;n++){
  lastroom=room;Tr4GeoQuery q=tr4_geo_query(w,room,x,y,z);room=q.room;
  if(q.valid&&q.ceiling<q.floor){
   if(y>q.floor){if(y-q.floor>=push){blocked=1;break;}y=q.floor;}
   if(y<q.ceiling){if(q.ceiling-y>=push){blocked=1;break;}y=q.ceiling;}
   valid_seen=1;
  }else if(valid_seen){blocked=1;break;}
  x+=dx;y+=dy;z+=dz;
 }
 if(n){x-=dx;y-=dy;z-=dz;}
 Tr4GeoQuery q=tr4_geo_query(w,lastroom,x,y,z);*end=(Tr4CameraPoint){x,y,z,q.room};return !blocked;
}
static inline Tr4CameraPoint tr4_geo_camera_ideal(const Tr4Geometry *w,Tr4CameraPoint target,Tr4CameraPoint current,int yaw,int elevation,int distance,Tr4CameraPoint *aim){
 Tr4CameraPoint candidates[5];int best=0;int64_t score=INT64_MAX;
 if(!elevation)elevation=-1820;elevation=tr4_geo_clamp(elevation,-15470,15470);
 int horizontal=tr4_geo_mul_shift(tr4_geo_cos(w,elevation),distance,14);
 Tr4GeoQuery q=tr4_geo_query(w,target.room,target.x,target.y,target.z);
 if(q.valid){int old=target.y;if(q.ceiling+16>q.floor-16)target.y=(q.ceiling+q.floor)>>1;else target.y=tr4_geo_clamp(target.y,q.ceiling+16,q.floor-16);if(old!=target.y)elevation=0;target.room=q.room;}
 *aim=target;
 for(int j=0;j<5;j++){
  int angle=j?(j-1)*16384:yaw;
  candidates[j]=(Tr4CameraPoint){target.x-tr4_geo_mul_shift(tr4_geo_sin(w,angle),horizontal,14),target.y+tr4_geo_mul_shift(tr4_geo_sin(w,elevation),distance,14),target.z-tr4_geo_mul_shift(tr4_geo_cos(w,angle),horizontal,14),target.room};
  int clear=tr4_geo_camera_los(w,&target,&candidates[j],200);
  if(!j){if(clear)return candidates[0];int64_t x=target.x-candidates[0].x,z=target.z-candidates[0].z;if(x*x+z*z>0x90000)return candidates[0];}
  else if(clear){Tr4CameraPoint test=current;if(tr4_geo_camera_los(w,&candidates[j],&test,0)){int64_t x=current.x-candidates[j].x,z=current.z-candidates[j].z,d=x*x+z*z;if(d<score){score=d;best=j;}}}
 }
 return candidates[best];
}
static inline void tr4_geo_camera_vertical(const Tr4Geometry *w,Tr4CameraPoint *p){
 Tr4GeoQuery q=tr4_geo_query(w,p->room,p->x,p->y,p->z);if(!q.valid||q.ceiling>=q.floor)return;
 if(p->y-255<q.ceiling&&p->y+255>q.floor)p->y=(q.ceiling+q.floor)>>1;
 else if(p->y+255>q.floor)p->y=q.floor-255;else if(p->y-255<q.ceiling)p->y=q.ceiling+255;
}
/* CameraCollisionBounds 0x444e00. Probe order matters at corners. */
static inline int tr4_geo_camera_bounds(const Tr4Geometry *w,Tr4CameraPoint *point,int radius,int vertical_first){
 Tr4CameraPoint p=*point;if(vertical_first)tr4_geo_camera_vertical(w,&p);
 const int dx[]={-1,0,1,0},dz[]={0,-1,0,1};
 for(int k=0;k<4;k++){Tr4GeoQuery side=tr4_geo_query(w,p.room,p.x+dx[k]*radius,p.y,p.z+dz[k]*radius);
  if(!side.valid||side.ceiling>=side.floor||p.y<side.ceiling||p.y>side.floor){if(k==0)p.x=(p.x&~1023)+radius;else if(k==1)p.z=(p.z&~1023)+radius;else if(k==2)p.x=(p.x|1023)-radius;else p.z=(p.z|1023)-radius;}}
 if(!vertical_first)tr4_geo_camera_vertical(w,&p);
 Tr4GeoQuery q=tr4_geo_query(w,p.room,p.x,p.y,p.z);if(!q.valid||q.ceiling>=q.floor||p.y<q.ceiling||p.y>q.floor)return 1;
 p.room=q.room;*point=p;return 0;
}
/* MoveCamera 443168..4434b5, geometric path with bounce disabled.
   The caller owns the ideal-position cache and any scripted camera shake. */
static inline void tr4_geo_camera_move(const Tr4Geometry *w,Tr4CameraPoint *position,const Tr4CameraPoint *target,const Tr4CameraPoint *ideal,int speed,uint8_t *blocked){
 if(speed<1)speed=1;
 Tr4CameraPoint p=*position;p.x+=(ideal->x-p.x)/speed;p.y+=(ideal->y-p.y)/speed;p.z+=(ideal->z-p.z)/speed;p.room=ideal->room;
 Tr4GeoQuery q=tr4_geo_query(w,p.room,p.x,p.y,p.z);
 if(p.y<q.ceiling||p.y>q.floor){
  tr4_geo_camera_los(w,target,&p,0);
  if(abs(p.x-ideal->x)<768&&abs(p.y-ideal->y)<768&&abs(p.z-ideal->z)<768){Tr4CameraPoint test=p;
   if(!tr4_geo_camera_los(w,ideal,&test,0)){*blocked=(uint8_t)(*blocked+1);if(*blocked>=8){p=*ideal;*blocked=0;}}
  }
 }
 q=tr4_geo_query(w,p.room,p.x,p.y,p.z);int valid=q.ceiling<q.floor&&q.ceiling!=TR4_NO_HEIGHT&&q.floor!=TR4_NO_HEIGHT;
 if(valid&&p.y-255<q.ceiling&&p.y+255>q.floor)p.y=(q.ceiling+q.floor)>>1;
 else if(valid&&p.y+255>q.floor)p.y=q.floor-255;
 else if(valid&&p.y-255<q.ceiling)p.y=q.ceiling+255;
 else if(!valid)p=*ideal;
 q=tr4_geo_query(w,p.room,p.x,p.y,p.z);p.room=q.room;*position=p;
}

/* TITLE.TR4 cutscene origins each lie inside a single room. The same bounds
   are tested by 44c9c0 before resolving vertical/horizontal room portals. */
static inline int tr4_geo_find_room(const Tr4Geometry *w,int x,int y,int z){
 for(uint32_t i=0;i<w->nr;i++){
  const Tr4GeoRoom *r=w->rooms+i;
  if(x<r->x+1024||x>r->x+(r->nx-1)*1024||z<r->z+1024||z>r->z+(r->nz-1)*1024||y<r->top||y>r->bottom)continue;
  Tr4GeoQuery q=tr4_geo_query(w,(int)i,x,y,z);
  if(q.valid&&y>=q.ceiling&&y<=q.floor)return q.room;
 }return -1;
}
static inline int tr4_geo_return(const Tr4Geometry *w,Tr4CameraPoint anchor,int yaw,const int32_t *view,Tr4CameraPoint *eye,Tr4CameraPoint *aim){
 Tr4CameraPoint target={anchor.x,anchor.y+w->high+((3*(w->low-w->high))>>2),anchor.z,anchor.room};
 Tr4GeoQuery q=tr4_geo_query(w,target.room,target.x,target.y,target.z);
 if(!q.valid||q.ceiling>=q.floor)return 0;
 target.room=q.room;
 Tr4CameraPoint current={view[0],view[1],view[2],anchor.room};
 Tr4CameraPoint ideal=tr4_geo_camera_ideal(w,target,current,yaw,0,1536,aim);
 tr4_geo_camera_bounds(w,&ideal,384,1);
 uint8_t blocked=0;tr4_geo_camera_move(w,&current,aim,&ideal,1,&blocked);*eye=current;
 return 1;
}
#endif
