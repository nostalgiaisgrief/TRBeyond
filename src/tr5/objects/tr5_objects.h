#ifndef TR5_OBJECTS_H
#define TR5_OBJECTS_H
#include "../camera/tr5_camera.h"
enum { TR5_OBJECT_COUNT = 465 };
typedef struct {
    Tr5Player pose;
    int16_t aim[4];
    int hit_status, hurt_by_lara, creature_active;
    int16_t spawn_room, charges;
    int32_t spawn_x, spawn_y, spawn_z;
    uint32_t damage_bits;
    int16_t guard_flags;
    int16_t marker_id, ai_mode, reached, fired;
    int16_t max_turn, attack, required, mood;
    uint32_t touch;
    uint16_t combat_flags;
    uint32_t mesh_bits;
    int swap_mesh;
    int object, flags, timer, trigger, status, active, hidden, one_shot, open;
    int16_t pickup_landing_y;
    int16_t trap_age, trap_speed, trap_delay;
    int16_t winch_room;
    int16_t turns, switch_locked, switch_used;
    int16_t pedestal_pickup, pedestal_switch, pedestal_link;
    int block_progress, block_floor, collidable;
    Tr5Sector *door_sector[4];
    Tr5Sector saved[4];
} Tr5Item;
typedef struct {
    Tr5Item *load, *carriage;
    int age, offset_x, offset_z, phase, axis;
} Tr5Crane;
typedef struct {
    int16_t object, y, z, pitch, yaw, roll, flags, label;
    uint32_t mask;
} Tr5InventoryDefinition;
typedef struct {
    uint16_t file_id, script_flags, num_grants, num_removals;
    uint8_t grants[100], removals[100];
    Tr5InventoryDefinition definitions[100];
    char labels[105][64];
    int16_t gun_frames[4][5], gun_height[4];
} Tr5InventoryScript;
typedef struct {
    int32_t count, bones[31][4], spheres[32][4];
} Tr5Skeleton;
enum { TR5_MAX_MISSILES = 24, TR5_MAX_IMPACTS = 32 };
typedef struct {
    int32_t x, y, z;
    int16_t room, yaw, pitch, roll, speed;
    int type, active;
    int16_t target, last[3], age, fall, rest;
} Tr5Missile;
typedef struct {
    int x, y, z, ticks, kind;
} Tr5Impact;
typedef struct {
    int x, y, z, inner, outer, speed, ticks, flags, colour;
} Tr5Wave;
typedef struct {
    Tr5Item *owner;
    int base, pieces[8], reward, height, phase, shift, tracking, life;
    int16_t timer, age, angle, beam_pitch;
    int target[3], eye[2][3], end[2][3];
} Tr5MechanicalHead;
typedef struct {
    int zoom, adjust, cooldown, fire;
    Tr5Point pos, target;
} Tr5Sight;
static inline int tr5_skeleton_slot(int object) {
    return object == 272 || object == 273 ? 90 + object - 272 : object;
}
typedef struct Tr5Objects {
    Tr5Sight sight;
    int decoy_delay, decoy_pressed;
    Tr5MechanicalHead head;
    Tr5Wave waves[16];
    Tr5Missile missiles[TR5_MAX_MISSILES];
    Tr5Impact impacts[TR5_MAX_IMPACTS];
    Tr5Crane crane;
    unsigned next_impact;
    Tr5Static **shattered;
    unsigned nshattered;
    int burning;
    Tr5Skeleton skeletons[92];
    Tr5JointCache lara_joints;
    int slots[5];
    Tr5Span boxes, overlaps, zones, ai_markers;
    int32_t creature_camera[3];
    Tr5InventoryScript script;
    uint8_t loaded[TR5_OBJECT_COUNT];
    Tr5Item *items;
    Tr5Item **platforms;
    unsigned nitems;
    int finished;
    unsigned fly_request, cut_request;
    uint64_t played_clips;
    uint8_t fly_once[256];
    int *pickup_owner;
    int inventory[TR5_OBJECT_COUNT], object_animations[TR5_OBJECT_COUNT];
    int flip_flags[256], flipped[256];
} Tr5Objects;
int tr5_objects_init(Tr5Motion *, const Tr5World *);
void tr5_objects_free(Tr5Motion *);
void tr5_objects_tick(Tr5Motion *, Tr5Player *, unsigned);
#endif
