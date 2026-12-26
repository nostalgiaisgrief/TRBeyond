#ifndef TR5_COMBAT_H
#define TR5_COMBAT_H
#include "../objects/tr5_objects.h"
#include "../camera/tr5_camera.h"
typedef struct {
    int16_t limits[12], aim_speed, spread, height, range;
    int8_t damage, recoil, flash, byte35;
    int16_t sound;
} Tr5WeaponInfo;
typedef int (*Tr5WeaponFire)(void *context, int type, int target, int16_t yaw, int16_t pitch);
typedef struct {
    int32_t x, y, z, radius;
} Tr5ShotSphere;
typedef struct {
    int fired, sphere, distance;
    int16_t pitch, yaw;
} Tr5Shot;
typedef struct {
    int count;
    int rooms[1024];
} Tr5LosRooms;
typedef struct {
    int slots[5], automatic, disabled, muzzle_y, camera_type, aim_camera_type;
} Tr5WeaponContext;
int tr5_cached_joint(const Tr5JointCache *cache, const Tr5Player *player, int joint, int32_t xyz[3]);
int tr5_lara_joint_cache(const Tr5Motion *w, const Tr5Player *p, Tr5JointCache *cache);
int tr5_item_spheres_view(const Tr5Motion *w, const Tr5Item *item, int skip_centers, const int16_t *joints,
                          int joint_count, const int32_t view[12], const int32_t origin[3],
                          Tr5ShotSphere *out);
const Tr5WeaponInfo *tr5_weapon_info(int type);
int tr5_target_point(const Tr5Motion *w, const Tr5Player *target, int32_t xyz[3]);
int tr5_actor_pose(const Tr5Motion *, const Tr5Item *, Tr5Matrix *, int);
int tr5_actor_point(const Tr5Motion *, const Tr5Item *, int, int, int, int, int[3]);
void tr5_vector_angles(const Tr5Motion *w, int32_t x, int32_t y, int32_t z, int16_t *yaw, int16_t *pitch);
Tr5Static *tr5_nearest_static(const Tr5Motion *, Tr5Point, Tr5Point, const Tr5LosRooms *, double);
int tr5_hit_scenery(Tr5Motion *, Tr5Point, Tr5Point, const Tr5LosRooms *, double);
int tr5_weapon_los(const Tr5Motion *w, Tr5Point start, Tr5Point *end, Tr5LosRooms *rooms);
void tr5_weapon_target_lock(const Tr5Motion *w, Tr5Player *p, const Tr5Player *target, int muzzle_y,
                            const int16_t limits[12]);
void tr5_weapon_acquire(const Tr5Motion *w, Tr5Player *p, const int slots[5], const int16_t limits[12],
                        int range, int automatic, int cycle, int disabled, int muzzle_y);
void tr5_firing_view(const Tr5Motion *w, Tr5Player *p, int pitch, int yaw, int roll, const int32_t origin[3],
                     float aspect, const int32_t phases[6], int32_t view[12]);
int tr5_hit_target(Tr5Item *item, uint16_t object_flags, int damage, int explosive, int has_creature);
Tr5Shot tr5_bullet_begin(int16_t *ammo, int16_t spread, int16_t pitch, int16_t yaw, int random_pitch,
                         int random_yaw);
void tr5_bullet_spheres(Tr5Shot *shot, const Tr5ShotSphere *spheres, int count);
Tr5Shot tr5_bullet_geometry(const Tr5Motion *w, Tr5Player *p, const Tr5Item *target, int type, int muzzle_y,
                            int16_t pitch, int16_t yaw, int random_pitch, int random_yaw, float aspect,
                            const int32_t phases[6], const int16_t *joints, int joint_count,
                            int32_t endpoint[3]);
void tr5_weapon_aim(Tr5WeaponArm *arm, int16_t speed, int16_t pitch, int16_t yaw);
void tr5_small_weapon_aim_pose(Tr5Player *p, int16_t speed, int16_t pitch, int16_t yaw, int camera_type);
void tr5_small_weapon_fire(const Tr5Motion *w, Tr5Player *p, unsigned input, Tr5WeaponFire fire,
                           void *context);
int tr5_small_weapon_tick(const Tr5Motion *w, Tr5Player *p, unsigned input, Tr5WeaponContext *c,
                          Tr5WeaponFire fire, void *context);

void tr5_combat_model(Tr5Objects *, const Tr5World *, unsigned, const uint8_t *);
void tr5_combat_item(Tr5Item *);
#endif
