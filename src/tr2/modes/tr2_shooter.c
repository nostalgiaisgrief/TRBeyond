#include "tr2_shooter.h"
#include "../world/tr2_world.h"
#include "../../shared/controls/shooter_common.h"
#include <math.h>
#include <stdlib.h>
Tr2Shooter tr2_shooter;
static double stick_x,stick_z;
static int locking;
static Tr2Position view_eye,aim_point;
static int limit(int n,int low,int high){return n<low?low:n>high?high:n;}
static int turn(int from,int to,int rate){return tr2_word(from+limit(tr2_word(to-from),-rate,rate));}
void tr2_tps_level(const Tr2Actor *a){int mode=tr2_shooter.mode;tr2_shooter=(Tr2Shooter){.mode=mode,.yaw=a->yaw,.pitch=-1820};stick_x=stick_z=0;}
int tr2_tps_active(const Tr2Level *l){return tr2_shooter.mode && l && l->world && !((Tr2World *)l->world)->cinematic_active && !((Tr2World *)l->world)->lara->extra_animation && ((Tr2World *)l->world)->lara->control.health>0;}
void tr2_tps_mouse(double dx,double dy){if(!tr2_shooter.mode)return;tr2_shooter.yaw=tr2_word(tr2_shooter.yaw+(int)lround(fmax(-4096,fmin(4096,dx))*24));tr2_shooter.pitch=limit(tr2_shooter.pitch-(int)lround(fmax(-4096,fmin(4096,dy))*24),-14000,14000);}
void tr2_tps_stick(double x,double z,int lock_on){stick_x=x;stick_z=z;locking=lock_on;}
int tr2_tps_lock_on(void){return locking;}
static void common_animation(void *ctx,TpsMotion *m,int id){
 const Tr2Level *l=ctx;const uint8_t *an=l->animations.data+id*32;m->animation=id;m->frame=tr2_i16(an+16);m->current=m->goal=tr2_i16(an+6);
}
uint32_t tr2_tps_input(const Tr2Level *l,Tr2Actor *a,uint32_t raw){
 if(!tr2_tps_active(l))return raw&~TR2_TPS_AIM;
 Tr2World *w=l->world;Tr2Shooter *s=&tr2_shooter;
 if(s->drop_yaw>0)s->drop_yaw-=4096;
 int jump=(raw&TR2_JUMP)!=0,pressed=jump&&!s->jump_held;s->jump_held=jump;s->aim_held=(raw&TR2_TPS_AIM)!=0;
 if(w->vehicle>=0)return raw&~(TR2_TPS_AIM|TR2_WALK|TR2_ROLL);
 uint32_t out=raw&~(15u|32u|TR2_DRAW_SELECTED|TR2_ROLL|TR2_TPS_AIM|TR2_LOOK);
 Tr2Combat *g=w->combat;
 if(s->aim_held){if(!a->gun_status)out|=TR2_DRAW_SELECTED;}
 else if(a->gun_status==4)out|=32;
 /* Selecting a weapon while aim is released changes selection, not draw state. */
 if(!s->aim_held && !a->gun_status && g->requested>=1 && g->requested<=7 && g->weapon!=8)g->weapon=g->requested;
 if(s->aim_held)out&=~TR2_ACTION; /* Combat gets the original action later. */
 double x=((raw&TR2_RIGHT)!=0)-((raw&TR2_LEFT)!=0),z=((raw&TR2_FORWARD)!=0)-((raw&TR2_BACK)!=0);
 if(!x && !z){x=stick_x;z=stick_z;}
 uint32_t local=(z>.1?TR2_FORWARD:0)|(z<-.1?TR2_BACK:0)|(x<-.1?TR2_LEFT:0)|(x>.1?TR2_RIGHT:0);
 int moving=fabs(x)+fabs(z)>.01,heading=tr2_word(s->yaw+(int)(atan2(x,z)*65536/6.283185307179586));
 int state=a->control.current;
 a->control.turn_rate=0;
 if(a->control.water_status==1 && state==41)return out;
 if(a->control.water_status==1 || a->control.water_status==2){
  TpsMotion m={a->control.animation,a->control.frame,state,a->control.goal,a->control.flags,a->yaw,a->pitch,a->speed,a->fall_speed,a->move_angle,a->control.water_status,0};
  TpsInput in={s->yaw,s->pitch,s->aim_held,a->gun_status==4,locking,jump,pressed,s->slope_jump,stick_x!=0 || stick_z!=0,stick_x,stick_z};
  uint32_t controls=tps_motion(&m,&in,raw,common_animation,(void *)l);
  a->control.animation=m.animation;a->control.frame=m.frame;a->control.current=m.current;a->control.goal=m.goal;a->control.water_status=m.water;a->yaw=m.yaw;a->pitch=m.pitch;a->fall_speed=m.fall_speed;
  return (out&~(15u|TR2_JUMP|TR2_WALK|TR2_ACTION))|controls;
 }
 /* Attached traversal owns orientation and retains its local directions. */
 if(state==10 || state==30 || state==31 || state==36 || state==37 || state==38 || (state>=56 && state<=61) || state==67)return out|local;
 if(state==24 || state==32){if(jump)s->slope_jump=1;return out;}
 if(!(a->control.flags&8))s->slope_jump=0;
 /* Wading is TR2-specific; keep its movement and jump restrictions. */
 if(a->control.water_status==4){if(moving){a->yaw=turn(a->yaw,heading,8192);out|=TR2_FORWARD;}else if(s->aim_held)a->yaw=turn(a->yaw,s->yaw,8192);return out&~TR2_JUMP;}
 TpsMotion m={a->control.animation,a->control.frame,a->control.current,a->control.goal,a->control.flags,a->yaw,a->pitch,a->speed,a->fall_speed,a->move_angle,0,0};
 TpsInput in={s->yaw,s->pitch,s->aim_held,a->gun_status==4,locking,jump,pressed,s->slope_jump,stick_x!=0 || stick_z!=0,stick_x,stick_z};
 uint32_t controls=tps_motion(&m,&in,raw,common_animation,(void *)l);
 a->control.animation=m.animation;a->control.frame=m.frame;a->control.current=m.current;a->control.goal=m.goal;a->control.flags=m.flags;a->yaw=m.yaw;a->pitch=m.pitch;a->speed=m.speed;a->fall_speed=m.fall_speed;a->move_angle=m.move_angle;
 return (out&~(15u|TR2_JUMP|TR2_WALK|TR2_ACTION))|controls;
}
static int geometry_room(void *ctx,TpsPoint *p){Tr2Sector sector;if(!tr2_find_sector(ctx,p->x,p->y,p->z,p->room,&sector))return 0;p->room=sector.room;return 1;}
static int geometry_heights(void *ctx,TpsPoint *p,int *floor,int *ceiling){Tr2Height h;Tr2Sector sector;if(!tr2_query(ctx,p->x,p->y,p->z,p->room,&h,&sector))return 0;*floor=h.floor;*ceiling=h.ceiling;p->room=sector.room;return 1;}
static int geometry_clear(void *ctx,TpsPoint *p){int floor,ceiling;if(!geometry_heights(ctx,p,&floor,&ceiling))return 0;const Tr2Level *l=ctx;const Tr2Room *r=l->rooms+p->room;return p->x>=r->x && p->x<r->x+r->nx*1024 && p->z>=r->z && p->z<r->z+r->nz*1024 && floor!=TR2_NO_HEIGHT && ceiling!=TR2_NO_HEIGHT && p->y<floor && p->y>ceiling;}
static double geometry_boxes(void *ctx,TpsPoint from,const double *d,double best){
 const Tr2Level *l=ctx;
 for(unsigned r=0;r<l->room_count;r++){int inactive=0;for(unsigned i=0;i<l->room_count;i++)if(l->rooms[i].alternate==(int)r){inactive=1;break;}if(inactive)continue;
  const Tr2Room *room=l->rooms+r;for(unsigned i=0;i<room->statics.count;i++){const uint8_t *s=room->statics.data+i*20;for(unsigned j=0;j<l->statics.count;j++){const uint8_t *def=l->statics.data+j*32;if(tr2_u32(def)!=tr2_u16(s+18))continue;if(!(tr2_u16(def+30)&1)){int b[6];for(int k=0;k<6;k++)b[k]=tr2_i16(def+18+k*2);best=tps_box_ray(from,d,tr2_i32(s),tr2_i32(s+4),tr2_i32(s+8),tr2_i16(s+12),b,best);}break;}}
 }
 Tr2World *w=l->world;for(unsigned i=0;i<w->count;i++){const Tr2Object *o=w->objects+i;if(o->id<67 || o->id>70 || o->status==3)continue;int b[6];if(tr2_best_bounds(l,&o->pose,b))best=tps_box_ray(from,d,o->pose.x,o->pose.y,o->pose.z,o->pose.yaw,b,best);}return best;
}
static TpsGeometry geometry(const Tr2Level *l){return (TpsGeometry){(void *)l,geometry_clear,geometry_heights,geometry_room,geometry_boxes};}
void tr2_tps_anchor(const Tr2Level *l,const Tr2Actor *a,double pos[3]){
 Tr2Position target={a->x,a->y,a->z,a->room,0};
 /* Follow the animation root through grabs, climbs and block interactions. */
 int state=a->control.current;
 if(state==10 || state==19 || state==30 || state==31 || (state>=36 && state<=40) || state==54 || state==55){
  if((unsigned)a->control.animation<l->animations.count && l->animations.count>11){const uint8_t *an=l->animations.data+a->control.animation*32,*idle=l->animations.data+11*32;
   int rate=an[4],frame=a->control.frame-tr2_i16(an+16);unsigned idle_offset=tr2_u32(idle);
   if(rate>0 && frame>=0){unsigned offset=tr2_u32(an)+(unsigned)(frame/rate)*an[5]*2,next=offset+an[5]*2;
    if(offset+18<=l->frames.count*2 && idle_offset+18<=l->frames.count*2){int root[3];int span=tr2_i16(an+18)-tr2_i16(an+16)-(frame/rate)*rate;if(span>rate)span=rate;
     for(int k=0;k<3;k++){int first=tr2_i16(l->frames.data+offset+12+k*2),last=span>0 && next+18<=l->frames.count*2?tr2_i16(l->frames.data+next+12+k*2):first;root[k]=first+(span>0?(last-first)*(frame%rate)/span:0)-tr2_i16(l->frames.data+idle_offset+12+k*2);}
     target.x+=tr2_asr(root[0]*tr2_cos(a->yaw)+root[2]*tr2_sin(a->yaw),14);target.y+=root[1];target.z+=tr2_asr(root[2]*tr2_cos(a->yaw)-root[0]*tr2_sin(a->yaw),14);
    }
   }
  }
 }
 pos[0]=target.x;pos[1]=target.y;pos[2]=target.z;
}
void tr2_tps_view(const Tr2Level *l,const Tr2Actor *a,const double pos[3],double eye[3],double target[3],int *room){
 TpsGeometry g=geometry(l);double actor[3]={a->x,a->y,a->z};tps_view(&g,pos,actor,a->room,a->yaw,a->control.current,a->control.water_status==1 || a->control.water_status==2,tr2_shooter.yaw,tr2_shooter.pitch,eye,target,room);
}
void tr2_tps_camera(const Tr2Level *l,const Tr2Actor *a,Tr2Camera *c){
 if(!tr2_tps_active(l))return;double pos[3],eye[3],target[3];int room;tr2_tps_anchor(l,a,pos);tr2_tps_view(l,a,pos,eye,target,&room);
 c->position=(Tr2Position){(int)eye[0],(int)eye[1],(int)eye[2],(int16_t)room,0};c->target=(Tr2Position){(int)target[0],(int)target[1],(int)target[2],(int16_t)room,0};c->shift=0;c->initialized=1;
}
static void update_aim(const Tr2Level *l,const Tr2Actor *a){
 Tr2Camera c={0};tr2_tps_camera(l,a,&c);view_eye=c.position;
 double yaw=tr2_shooter.yaw*TPS_TAU/65536,pitch=tr2_shooter.pitch*TPS_TAU/65536;
 TpsPoint from={view_eye.x,view_eye.y,view_eye.z,view_eye.room},to={from.x+(int)(sin(yaw)*cos(pitch)*16384),from.y-(int)(sin(pitch)*16384),from.z+(int)(cos(yaw)*cos(pitch)*16384),from.room};TpsGeometry g=geometry(l);tps_world_ray(&g,from,&to);
 aim_point=(Tr2Position){to.x,to.y,to.z,(int16_t)to.room,0};
 tr2_tps_enemy_ray(l,&view_eye,&aim_point);
}
int tr2_tps_aim(const Tr2Level *l,const Tr2Actor *a,int16_t angles[2]){
 if(!tr2_tps_active(l) || locking || ((Tr2World *)l->world)->vehicle>=0)return 0;
 update_aim(l,a);
 tr2_weapon_angles(aim_point.x-a->x,aim_point.y-(a->y-(((Tr2World *)l->world)->combat->weapon>=4?500:650)),aim_point.z-a->z,angles);angles[0]=tr2_word(angles[0]-a->yaw);if(((Tr2World *)l->world)->combat->weapon>=6)angles[1]=tr2_word(angles[1]-a->pitch);return 1;
}

int tr2_tps_projectile_aim(const Tr2Level *l,Tr2Actor *projectile){
 if(!tr2_tps_active(l) || locking)return 0;
 int16_t angles[2];tr2_weapon_angles(aim_point.x-projectile->x,aim_point.y-projectile->y,aim_point.z-projectile->z,angles);
 projectile->yaw=angles[0];projectile->pitch=angles[1];return 1;
}
