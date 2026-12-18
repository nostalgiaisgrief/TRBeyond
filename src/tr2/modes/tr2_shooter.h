#ifndef TR2_SHOOTER_H
#define TR2_SHOOTER_H
#include "../runtime/tr2_runtime.h"
/* Separate extension: original world/snapshot structures retain their ABI. */
typedef struct { int32_t mode,yaw,pitch,jump_held,aim_held,slope_jump,drop_yaw; } Tr2Shooter;
extern Tr2Shooter tr2_shooter;
enum { TR2_TPS_AIM=1u<<21 };
void tr2_tps_level(const Tr2Actor *a);
void tr2_tps_mouse(double dx,double dy);
void tr2_tps_stick(double x,double z,int lock_on);
int tr2_tps_lock_on(void);
uint32_t tr2_tps_input(const Tr2Level *l,Tr2Actor *a,uint32_t input);
void tr2_tps_anchor(const Tr2Level *l,const Tr2Actor *a,double pos[3]);
void tr2_tps_view(const Tr2Level *l,const Tr2Actor *a,const double pos[3],double eye[3],double target[3],int *room);
void tr2_tps_camera(const Tr2Level *l,const Tr2Actor *a,Tr2Camera *c);
int tr2_tps_active(const Tr2Level *l);
int tr2_tps_aim(const Tr2Level *l,const Tr2Actor *a,int16_t angles[2]);
int tr2_tps_projectile_aim(const Tr2Level *l,Tr2Actor *projectile);
void tr2_tps_enemy_ray(const Tr2Level *l,const Tr2Position *origin,Tr2Position *hit);
int tr2_slot_mode(const char *path);
#endif
