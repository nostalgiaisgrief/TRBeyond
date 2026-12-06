/* Flat ledge traversal reconstructed from 0x422480, 0x425130,
   0x425650, 0x4230e0 and 0x425fa0. */
static int frame_bound(const Tr4GWorld *w,const Tr4GPlayer *p,int component){
 const Tr4GAnimation *a=&w->animations[p->animation];if(!a->rate)return 0;
 int f=p->frame-a->base,index=f/a->rate,rem=f%a->rate,span=a->rate;
 if((index+1)*span>a->end)span=a->end-index*a->rate;
 unsigned off=a->offset/2+(unsigned)index*a->size+(unsigned)component;if(off>=w->nf)return 0;int v=w->frames[off];
 if(rem&&span>0&&off+a->size<w->nf)v+=(w->frames[off+a->size]-v)*rem/span;return v;
}
static int cardinal_yaw(int angle,int tolerance,int *aligned){
 int nearest=((uint16_t)(angle+8192)>>14)*16384;if(abs((int16_t)(angle-nearest))>tolerance)return 0;*aligned=(int16_t)nearest;return 1;
}
static void align_wall(Tr4GPlayer *p,int distance){
 int quad=(uint16_t)p->yaw>>14;
 if(quad==0)p->z=(p->z|1023)-distance;else if(quad==1)p->x=(p->x|1023)-distance;
 else if(quad==2)p->z=(p->z&~1023)+distance;else p->x=(p->x&~1023)+distance;
}
#include "tr4_ladder.h"
#include "tr4_monkey.h"
static int try_vault(const Tr4GWorld *w,Tr4GPlayer *p,Tr4GContact *c,unsigned input){
 int angle;if(!(input&TR_ACTION)||p->gun_status||c->type!=1||!cardinal_yaw(p->yaw,5460,&angle))return 0;
 int front=c->front.floor;if(abs(c->left.floor-c->right.floor)>=60)return 0;
 if(front>=-896&&front<=-384){
  if(front-c->front.ceiling<0||c->left.floor-c->left.ceiling<0||c->right.floor-c->right.ceiling<0)return 0;
  int high=front< -640;animation_only(w,p,high?42:50);p->state=19;p->goal=2;p->y+=front+(high?768:512);p->gun_status=1;
 }else if(front>=-1920&&front< -896){set_animation(w,p,11);p->goal=28;p->fall_override=(int16_t)(-3-(int)sqrt((double)(-9600-12*front)));tr4g_animate(w,p);}
 else if(p->climb&&front<=-1920&&c->left.floor<=-1920&&c->right.floor<=-2048&&c->mid.ceiling<=-1158){set_animation(w,p,11);p->goal=28;p->fall_override=-116;tr4g_animate(w,p);p->yaw=(int16_t)angle;shift_player(p,c);align_wall(p,100);return 1;}
 else if(p->climb&&c->mid.ceiling<=-518){
  shift_player(p,c);int a,b,shift;
  if(climb_position(w,p,100,220,-700,512,&a)!=1||climb_position(w,p,100,-220,-700,512,&b)!=1||!climb_shift(a,b,&shift))return 0;
  p->y+=shift;set_animation(w,p,11);p->goal=56;tr4g_animate(w,p);p->yaw=(int16_t)angle;p->gun_status=1;return 1;
 }else return 0;
 p->yaw=(int16_t)angle;shift_player(p,c);align_wall(p,100);return 1;
}
static int vault_control(const Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 p->move_angle=p->yaw;Tr4GContact c=contact_radius(w,p,p,762,32512,-384,0,1,102);return try_vault(w,p,&c,input);
}
static int grab_ledge(const Tr4GWorld *w,Tr4GPlayer *p,Tr4GContact *c,unsigned input,int standing){
 if(standing&&(input&TR_ACTION)&&!p->gun_status&&p->monkey&&c->type==8){set_animation(w,p,233);p->gravity=0;p->speed=p->fall=0;p->gun_status=1;Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);p->y=q.ceiling+704;return 1;}
 int angle;if(!(input&TR_ACTION)||p->gun_status||c->type!=1||c->mid.ceiling> -384||(!standing&&c->mid.floor<200)||!cardinal_yaw(p->yaw,6370,&angle))return 0;
 int d=c->front.floor-frame_bound(w,p,2),edge=0,ladder=0;
 if(!((d<=0&&d+p->fall>=0)||(d>=0&&d+p->fall<=0))){int top=p->y+frame_bound(w,p,2),next=top+p->fall;if((top>>8)==(next>>8)||!climb_hang(w,p,c))return 0;edge=(p->fall>0?next:top)&~255;ladder=1;}
 else if(abs(c->left.floor-c->right.floor)>=60)return 0;
 set_animation(w,p,96);if(standing)p->frame+=12;p->y+=c->front.floor-frame_bound(w,p,2);
 if(ladder)p->y=edge-frame_bound(w,p,2)+4;
 p->yaw=(int16_t)angle;p->x+=c->sx;p->z+=c->sz;if(!standing)align_wall(p,100);
 p->gravity=!standing;p->speed=(int16_t)(standing?0:2);p->fall=(int16_t)(standing?0:1);p->gun_status=1;return 1;
}
static int hang_adjust(const Tr4GWorld *w,Tr4GPlayer *p,const Tr4GPlayer *old,unsigned input,Tr4GContact *out){
 int quad=(uint16_t)(p->yaw+8192)>>14;int facing=p->move_angle;
 Tr4GQuery ahead=ahead_query(w,p,facing,100,762);int near_floor=ahead.floor-p->y<200;
 Tr4GQuery head=ahead_query(w,p,facing,100,0);int ahead_ceiling=(int16_t)(head.ceiling==TR_NO_HEIGHT?TR_NO_HEIGHT:head.ceiling-p->y);
 if(quad==0)p->z+=4;else if(quad==1)p->x+=4;else if(quad==2)p->z-=4;else p->x-=4;
 p->move_angle=p->yaw;Tr4GContact c=contact_radius(w,p,old,762,32512,-384,0,0,p->state==10?100:102);*out=c;
 if(p->climb){
  if(!(input&TR_ACTION)||p->health<=0){set_animation(w,p,34);p->y+=256;p->gravity=1;p->speed=2;p->fall=1;p->gun_status=0;return 0;}
  p->move_angle=(int16_t)facing;if(!climb_hang(w,p,&c)){
   if(p->animation!=201&&p->animation!=202){
    if(p->state==30||p->state==31){int high=(p->state==31)?(quad==0||quad==3):(quad==1||quad==2);int value=(quad&1)?old->z:old->x;value=high?(value&~0x6f)|0x390:(value&~0x38f)|0x70;if(quad&1)p->z=value;else p->x=value;}
    p->y=old->y;set_animation(w,p,96);p->frame+=21;
   }return 1;
  }
  if(p->animation==96&&p->frame==w->animations[96].base+21&&climb_stance(w,p))p->goal=56;return 0;
 }
 if(!(input&TR_ACTION)||p->health<=0||c.front.floor>0){set_animation(w,p,28);p->frame+=9;p->x+=c.sx;p->z+=c.sz;p->y+=frame_bound(w,p,3);p->gravity=1;p->speed=2;p->fall=1;p->gun_status=0;return 0;}
 int side=(int16_t)(facing-p->yaw)==-16384?-100:(int16_t)(facing-p->yaw)==16384?100:0;
 if(near_floor&&(int16_t)(ahead.floor-p->y)>0&&((side>0&&c.left.floor>c.right.floor)||(side<0&&c.left.floor<c.right.floor)))near_floor=0;
 Tr4GSample left,right;secondary_sides(w,p,762,p->state==10?100:102,&left,&right);
 int delta=c.front.floor-frame_bound(w,p,2),uneven=0,x=p->x,z=p->z;
 if(quad==0)x+=side;else if(quad==1)z-=side;else if(quad==2)x-=side;else z+=side;
 p->move_angle=(int16_t)facing;
 if(tr4g_surface_flags(w,p->room,x,p->y,z)&(256u<<quad)){if(!climb_hang(w,p,&c))delta=0;}
 else if(abs(left.floor-right.floor)>=60)uneven=(side<0&&left.floor!=c.front.floor)||(side>0&&right.floor!=c.front.floor);
 if(uneven||c.mid.ceiling>=0||c.type!=1||near_floor||traversal_static_blocked(w,p)||ahead_ceiling> -950||abs(delta)>60){p->x=old->x;p->y=old->y;p->z=old->z;if(p->state==30||p->state==31){set_animation(w,p,96);p->frame+=21;}return 1;}
 if(quad==0||quad==2)p->z+=c.sz;else p->x+=c.sx;p->y+=delta;return 0;
}
#include "tr4_hang_corners.h"
static int traversal_collision(const Tr4GWorld *w,Tr4GPlayer *p,const Tr4GPlayer *old,unsigned input){
 if(ladder_collision(w,p,old,input)||monkey_collision(w,p,old,input))return 1;
 if(p->state==19||p->state==54||p->state==55||(p->state>=107&&p->state<=110)){p->move_angle=p->yaw;return 1;}
 if(p->state!=10&&p->state!=30&&p->state!=31)return 0;
 int state=p->state;p->gravity=0;p->fall=0;p->move_angle=(int16_t)(p->yaw+(state==30?-16384:state==31?16384:0));
 Tr4GContact c={0};
 if(state==30||state==31){hang_adjust(w,p,old,input,&c);p->move_angle=(int16_t)(p->yaw+(state==30?-16384:16384));return 1;}
 if(p->animation==96&&p->frame==w->animations[96].base+21){
  if(input&(TR_LEFT|TR_STEP_LEFT|TR_RIGHT|TR_STEP_RIGHT)){
   int left=(input&(TR_LEFT|TR_STEP_LEFT))!=0;Tr4GPlayer test=*p,previous=*p;test.move_angle=(int16_t)(test.yaw+(left?-16384:16384));
   test.x+=mul_shift(tr4g_sin(w,test.move_angle),16,14);test.z+=mul_shift(tr4g_cos(w,test.move_angle),16,14);
    Tr4GContact side;int blocked=hang_adjust(w,&test,&previous,input,&side);
    p->y=test.y;p->move_angle=(int16_t)(p->yaw+(left?-16384:16384));
    if(!blocked){p->goal=(int16_t)(left?30:31);return 1;}
    int corner=hang_corner(w,p,old,left,&side);if(corner){p->goal=(int16_t)(corner>0?(left?107:108):(left?109:110));return 1;}
  }
 }
 /* 4230e0 samples four units toward the wall before it applies the
    collision shift. 425fa0 uses those same side samples for the pull-up. */
 Tr4GPlayer probe=*p;int quad=(uint16_t)(p->yaw+8192)>>14;
 if(quad==0)probe.z+=4;else if(quad==1)probe.x+=4;else if(quad==2)probe.z-=4;else probe.x-=4;
 probe.move_angle=p->move_angle=p->yaw;hang_adjust(w,p,old,input,&c);
 if(p->animation==96&&p->frame==w->animations[96].base+21){
  Tr4GSample left,right;secondary_sides(w,&probe,762,100,&left,&right);
  int clearance=(input&TR_CROUCH)?-256:0; /* 4260d9..42613b */
  if((input&TR_FORWARD)&&c.front.floor> -850&&c.front.floor< -650&&c.front.floor-c.front.ceiling>=clearance&&c.front.floor-left.ceiling>=clearance&&c.front.floor-right.ceiling>=clearance&&abs(left.floor-right.floor)<60)p->goal=(input&TR_CROUCH)?87:(input&TR_WALK)?54:19;
  else if(p->climb&&(((input&TR_FORWARD)&&c.mid.ceiling<=-256&&abs(left.ceiling-right.ceiling)<60)||((input&TR_BACK)&&c.mid.floor>344))){
   if(climb_stance(w,p))p->goal=56;else set_animation(w,p,(input&TR_FORWARD)?187:188);
  }
 }return 1;
}


