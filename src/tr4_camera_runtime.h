/* Root tomb4.exe: Camera LOS 4451c0, chase selection 4435e0.
   Gameplay-independent, integer world coordinates, one update per 30 Hz tick. */
int tr4g_camera_los(const Tr4GWorld *w,const Tr4GCameraPoint *start,Tr4GCameraPoint *end,int push){
 int dx=(end->x-start->x)>>3,dy=(end->y-start->y)>>3,dz=(end->z-start->z)>>3;
 int x=start->x,y=start->y,z=start->z,room=start->room,lastroom=room,valid_seen=0,blocked=0,n;
 for(n=0;n<8;n++){
  lastroom=room;Tr4GQuery q=tr4g_query(w,room,x,y,z);room=q.room;
  if(q.valid&&q.ceiling<q.floor){
   if(y>q.floor){if(y-q.floor>=push){blocked=1;break;}y=q.floor;}
   if(y<q.ceiling){if(q.ceiling-y>=push){blocked=1;break;}y=q.ceiling;}
   valid_seen=1;
  }else if(valid_seen){blocked=1;break;}
  x+=dx;y+=dy;z+=dz;
 }
 if(n){x-=dx;y-=dy;z-=dz;}
 Tr4GQuery q=tr4g_query(w,lastroom,x,y,z);*end=(Tr4GCameraPoint){x,y,z,q.room};return !blocked;
}
Tr4GCameraPoint tr4g_camera_ideal(const Tr4GWorld *w,Tr4GCameraPoint target,Tr4GCameraPoint current,int yaw,int elevation,int distance){
 Tr4GCameraPoint candidates[5];int best=0;int64_t score=INT64_MAX;
 if(!elevation)elevation=-1820;elevation=clamp(elevation,-15470,15470);
 int horizontal=mul_shift(tr4g_cos(w,elevation),distance,14);
 Tr4GQuery q=tr4g_query(w,target.room,target.x,target.y,target.z);
 if(q.valid){int old=target.y;if(q.ceiling+16>q.floor-16)target.y=(q.ceiling+q.floor)>>1;else target.y=clamp(target.y,q.ceiling+16,q.floor-16);if(old!=target.y)elevation=0;target.room=q.room;}
 for(int j=0;j<5;j++){
  int angle=j?(j-1)*16384:yaw;
  candidates[j]=(Tr4GCameraPoint){target.x-mul_shift(tr4g_sin(w,angle),horizontal,14),target.y+mul_shift(tr4g_sin(w,elevation),distance,14),target.z-mul_shift(tr4g_cos(w,angle),horizontal,14),target.room};
  int clear=tr4g_camera_los(w,&target,&candidates[j],200);
  if(!j){if(clear)return candidates[0];int64_t x=target.x-candidates[0].x,z=target.z-candidates[0].z;if(x*x+z*z>0x90000)return candidates[0];}
  else if(clear){Tr4GCameraPoint test=current;if(tr4g_camera_los(w,&candidates[j],&test,0)){int64_t x=current.x-candidates[j].x,z=current.z-candidates[j].z,d=x*x+z*z;if(d<score){score=d;best=j;}}}
 }
 return candidates[best];
}
static void camera_vertical(const Tr4GWorld *w,Tr4GCameraPoint *p){
 Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);if(!q.valid||q.ceiling>=q.floor)return;
 if(p->y-255<q.ceiling&&p->y+255>q.floor)p->y=(q.ceiling+q.floor)>>1;
 else if(p->y+255>q.floor)p->y=q.floor-255;else if(p->y-255<q.ceiling)p->y=q.ceiling+255;
}
/* CameraCollisionBounds 0x444e00. Probe order matters at corners. */
int tr4g_camera_bounds(const Tr4GWorld *w,Tr4GCameraPoint *point,int radius,int vertical_first){
 Tr4GCameraPoint p=*point;if(vertical_first)camera_vertical(w,&p);
 const int dx[]={-1,0,1,0},dz[]={0,-1,0,1};
 for(int k=0;k<4;k++){Tr4GQuery side=tr4g_query(w,p.room,p.x+dx[k]*radius,p.y,p.z+dz[k]*radius);
  if(!side.valid||side.ceiling>=side.floor||p.y<side.ceiling||p.y>side.floor){if(k==0)p.x=(p.x&~1023)+radius;else if(k==1)p.z=(p.z&~1023)+radius;else if(k==2)p.x=(p.x|1023)-radius;else p.z=(p.z|1023)-radius;}}
 if(!vertical_first)camera_vertical(w,&p);
 Tr4GQuery q=tr4g_query(w,p.room,p.x,p.y,p.z);if(!q.valid||q.ceiling>=q.floor||p.y<q.ceiling||p.y>q.floor)return 1;
 p.room=q.room;*point=p;return 0;
}
/* MoveCamera 443168..4434b5, geometric path with bounce disabled.
   The caller owns the ideal-position cache and any scripted camera shake. */
void tr4g_camera_move(const Tr4GWorld *w,Tr4GCameraPoint *position,const Tr4GCameraPoint *target,const Tr4GCameraPoint *ideal,int speed,uint8_t *blocked){
 if(speed<1)speed=1;
 Tr4GCameraPoint p=*position;p.x+=(ideal->x-p.x)/speed;p.y+=(ideal->y-p.y)/speed;p.z+=(ideal->z-p.z)/speed;p.room=ideal->room;
 Tr4GQuery q=tr4g_query(w,p.room,p.x,p.y,p.z);
 if(p.y<q.ceiling||p.y>q.floor){
  tr4g_camera_los(w,target,&p,0);
  if(abs(p.x-ideal->x)<768&&abs(p.y-ideal->y)<768&&abs(p.z-ideal->z)<768){Tr4GCameraPoint test=p;
   if(!tr4g_camera_los(w,ideal,&test,0)){*blocked=(uint8_t)(*blocked+1);if(*blocked>=8){p=*ideal;*blocked=0;}}
  }
 }
 q=tr4g_query(w,p.room,p.x,p.y,p.z);int valid=q.ceiling<q.floor&&q.ceiling!=TR_NO_HEIGHT&&q.floor!=TR_NO_HEIGHT;
 if(valid&&p.y-255<q.ceiling&&p.y+255>q.floor)p.y=(q.ceiling+q.floor)>>1;
 else if(valid&&p.y+255>q.floor)p.y=q.floor-255;
 else if(valid&&p.y-255<q.ceiling)p.y=q.ceiling+255;
 else if(!valid)p=*ideal;
 q=tr4g_query(w,p.room,p.x,p.y,p.z);p.room=q.room;*position=p;
}
static void camera_chase_tick(const Tr4GWorld *w,const Tr4GPlayer *p,Tr4GCamera *c,int reset,int fly_return){
 int low=frame_bound(w,p,2),high=frame_bound(w,p,3);
 Tr4GCameraPoint target={p->x,p->y+high+((3*(low-high))>>2),p->z,p->room};
 Tr4GCameraPoint anchor=target;
 reset=reset||!c->initialized;
 if(!reset){target.x=c->target.x+((target.x-c->target.x)>>2);target.y=c->target.y+((target.y-c->target.y)>>2);target.z=c->target.z+((target.z-c->target.z)>>2);}
 Tr4GQuery q=tr4g_query(w,target.room,target.x,target.y,target.z);
 /* A smoothed target can cut through a pillar. Falling back to yesterday's
    target repeats the same invalid step forever; recover to Lara instead. */
 if(!q.valid||q.ceiling>=q.floor){target=anchor;q=tr4g_query(w,target.room,target.x,target.y,target.z);}
 if(q.valid){target.room=q.room;target.y=q.ceiling+16>q.floor-16?(q.ceiling+q.floor)/2:clamp(target.y,q.ceiling+16,q.floor-16);}
 int elevation=w->rope_control.camera_elevation,distance=w->rope_control.camera_distance?w->rope_control.camera_distance:1536,angle=p->yaw;
 if(p->state==80||p->state==81||p->state==84||p->state==85||p->state==86)elevation=-4186;
 if(p->state==39||p->state==98){angle-=23660;elevation=-2730;distance=1024;}
 /* UsePuzzle control 427500 positions the camera beside the receptacle. */
 if(p->state==43){angle-=14560;elevation=-4550;distance=1024;}
 /* Corner controls 426d70/426dc0/426e10/426e60 request these views. */
 if(p->state>=107&&p->state<=110){angle+=(p->state==107||p->state==110)?16384:-16384;elevation=-6144;}
 Tr4GCameraPoint old=reset&&!fly_return?(Tr4GCameraPoint){p->x,p->y-1024,p->z-100,p->room}:c->position,ideal=tr4g_camera_ideal(w,target,old,angle,elevation,distance);
 tr4g_camera_bounds(w,&ideal,384,1);Tr4GCameraPoint next=ideal;
 if(fly_return){uint8_t blocked=0;tr4g_camera_move(w,&old,&target,&ideal,1,&blocked);c->position=old;c->target=target;c->initialized=1;return;}
 if(!reset){next.x=old.x+(ideal.x-old.x)/10;next.y=old.y+(ideal.y-old.y)/10;next.z=old.z+(ideal.z-old.z)/10;}
 /* Only clip a genuinely obstructed smoothing segment: successful LOS shortens
    its output to 7/8, which must not be fed back every frame. */
 Tr4GCameraPoint visible=next;if(!tr4g_camera_los(w,&target,&visible,0))next=visible;
 camera_vertical(w,&next);q=tr4g_query(w,next.room,next.x,next.y,next.z);
 if(!q.valid||next.y<q.ceiling||next.y>q.floor){
  /* Eight-point LOS can miss a narrow corner between samples. Recover to
     the current ideal rather than repeatedly holding a stranded position. */
  next=ideal;q=tr4g_query(w,next.room,next.x,next.y,next.z);
  if(!q.valid||next.y<q.ceiling||next.y>q.floor){next=target;q=tr4g_query(w,next.room,next.x,next.y,next.z);}
 }
 if(q.valid)next.room=q.room;
 c->target=target;c->position=next;c->initialized=1;
}
void tr4g_camera_tick(const Tr4GWorld *w,const Tr4GPlayer *p,Tr4GCamera *c,int reset){
 camera_chase_tick(w,p,c,reset,0);
}
