#ifndef TR4_GAMEPLAY_H
#define TR4_GAMEPLAY_H
#include "../ui/tr4_title_pose.h"
typedef struct {
 uint32_t offset;uint8_t rate,size;int16_t state;
 int32_t velocity,acceleration,lateral,lateral_acceleration;
 int16_t base,end,next,next_frame,num_states,states,num_commands,commands;
} Tr4Animation;
typedef struct {
 Tr4Geometry geometry;Tr4Animation *animations;
 int16_t *states,*dispatches,*commands,*frames;
 uint32_t na,ns,nd,nc,nf;
 int32_t bones[14][4];
} Tr4Gameplay;
typedef struct {
 int32_t x,y,z;int16_t yaw,move_angle,room,animation,frame,state,goal,speed,fall;
 int16_t fall_override,gun_status;int gravity,moving;
} Tr4Player;
/* The host consumes sound/effect commands in original command order. This
   animation core does not replace world effects, water tests or rope control. */
typedef void (*Tr4AnimationEvent)(void *context,int command,uint16_t value,Tr4Player *player);
int tr4_gameplay_load(Tr4Gameplay *w,const char *directory);
void tr4_gameplay_close(Tr4Gameplay *w);
int tr4_player_reset(const Tr4Gameplay *w,Tr4Player *p);
int tr4_player_animate(const Tr4Gameplay *w,Tr4Player *p,Tr4AnimationEvent event,void *context);
/* Stored frame pose, before render interpolation or equipment overrides. */
int tr4_player_frame_pose(const Tr4Gameplay *w,int animation,int frame,Tr4PoseMatrix out[15]);
#endif
