#ifndef TR5_PLAYER_H
#define TR5_PLAYER_H
#include "../data/tr5_world.h"
#define TR5_NO_HEIGHT (-32512)
typedef struct {
    uint32_t offset;
    uint8_t rate, size;
    int16_t state;
    int32_t velocity, acceleration, lateral, lateral_acceleration;
    int16_t base, end, next, next_frame, num_states, states, num_commands, commands;
} Tr5Animation;
typedef struct {
    int32_t room, x, y, z, yaw, bounds[6], instance, object, broken, source_room;
} Tr5Static;
typedef struct {
    int32_t joint[15][12];
} Tr5JointCache;
typedef struct {
    struct Tr5Objects *objects;
    Tr5Animation *animations;
    int16_t *states, *dispatches, *commands, *frames, *trig;
    uint32_t na, ns, nd, nc, nf;
    int32_t bones[14][4];
    int32_t angle_base[8];
    int16_t atan_table[2049];
    Tr5Room *rooms;
    uint32_t nr;
    uint16_t *floor;
    uint32_t nfloor;
    Tr5Static *statics;
    uint32_t nstatic;
    int32_t *hang_corner; /* Root e5be3e/e5be42, persistent movement state. */
    int32_t start[5];
    int32_t hair_bones[6][3], hair_spheres[5][4];
    uint32_t control_rng;
} Tr5Motion;
typedef struct {
    int32_t x, y, z;
    int16_t yaw, roll, room, animation, frame, state, goal, speed, fall, turn;
    int gravity, blocked, run_jump;
    uint32_t ticks;
    int16_t move_angle, slide_angle, health;
    int16_t gun_status, fall_override;
    int low_clearance;
    int interaction, moving;
    uint8_t rope_delay, rope_exit, rope_balance;
    int selected_inventory, inventory_request;
    int16_t head_yaw, head_pitch, torso_yaw, torso_pitch;
    int looking;
    int16_t pitch, water_status, air, dive_count;
    int water_surface_distance;
    struct {
        int16_t pitch, demand, ballast, air_fraction, breath_clock, breath_delay;
        uint8_t active, leaking, stress, impact_delay;
    } suit;
    int sounds[16], nsounds;
    struct Tr5Equipment {
        struct Tr5WeaponArm {
            int16_t frame, animation, lock, pitch, yaw, roll, flash;
        } arms[2];
        int target, events;
        int sound_flags[2], smoke[2], smoke_type, shells;
        uint32_t shots;
        int16_t target_yaw, target_pitch;
        int candidates[8], history[8];
        int type, requested, last, owns_pistols;
        uint8_t owned[7];
        int16_t ammo[9];
        uint32_t clear_cutscene_flags;
    } weapon;
    int holster, hand_objects[2];
    uint8_t secrets_level, secrets_total, secrets_arc[4], medipacks_used;
    int16_t poison, poison_target;
} Tr5Player;
typedef struct Tr5WeaponArm Tr5WeaponArm;
typedef struct {
    int floor, ceiling, type;
} Tr5Sample;
typedef struct {
    Tr5Sample mid, front, left, right;
    int sx, sy, sz, type, tilt_x, tilt_z;
} Tr5Contact;
typedef struct {
    int room, sector, floor, ceiling, tilt_x, tilt_z, type, valid;
} Tr5Query;
typedef struct {
    float m[16];
} Tr5Matrix;
enum {
    TR5_FORWARD = 1,
    TR5_BACK = 2,
    TR5_LEFT = 4,
    TR5_RIGHT = 8,
    TR5_JUMP = 16,
    TR5_DRAW = 32,
    TR5_ACTION = 64,
    TR5_WALK = 128,
    TR5_LOOK = 512,
    TR5_STEP_LEFT = 1024,
    TR5_STEP_RIGHT = 2048,
    TR5_ROLL = 4096,
    TR5_CROUCH = 0x20000000,
    TR5_SPRINT = 0x40000000
};
unsigned tr5_look_input(Tr5Player *, unsigned);
int tr5_sin(const Tr5Motion *w, int angle);
int tr5_cos(const Tr5Motion *w, int angle);
void tr5_animate(const Tr5Motion *w, Tr5Player *p);
int tr5_water_height(const Tr5Motion *w, int room, int x, int z);
int tr5_water_depth(const Tr5Motion *w, int room, int x, int y, int z);
void tr5_water_control(const Tr5Motion *w, Tr5Player *p, unsigned input);
void tr5_underwater_tick(Tr5Motion *w, Tr5Player *p, unsigned input);
void tr5_surface_tick(const Tr5Motion *w, Tr5Player *p, unsigned input);
void tr5_water_transition(const Tr5Motion *w, Tr5Player *p);
int tr5_motion_init(Tr5Motion *, const Tr5World *, const char *);
void tr5_motion_free(Tr5Motion *);
void tr5_start_dive(const Tr5Motion *, Tr5Player *);
void tr5_reset(const Tr5Motion *, Tr5Player *);
Tr5Query tr5_query(const Tr5Motion *, int, int, int, int);
void tr5_tick(Tr5Motion *, Tr5Player *, unsigned);
int tr5_frame_bounds(const Tr5Motion *, const Tr5Player *, int[6]);
int tr5_clip_pose(const Tr5Motion *, const int16_t[45], Tr5Matrix[15]);
int tr5_model_pose(const Tr5Motion *, const Tr5Player *, const int32_t *, int, Tr5Matrix *);
int tr5_pose(const Tr5Motion *, const Tr5Player *, Tr5Matrix[15]);
int tr5_joint_bend(const Tr5Motion *, int, const int[3], const int[3]);
int tr5_head(const Tr5Motion *, const Tr5Player *, int[3]);
int tr5_head_point(const Tr5Motion *, const Tr5Player *, int[3]);
int tr5_static_push(const Tr5Motion *, Tr5Player *, Tr5Player *, const Tr5Static *, int);
int tr5_static_overlap(const Tr5Motion *, const Tr5Player *, const Tr5Static *, int);
typedef struct {
    int32_t x, y, z, vx, vy, vz;
    int16_t pitch, yaw;
} Tr5HairPoint;
typedef struct {
    Tr5HairPoint point[7];
    int initialized, wind, wind_angle, wind_target;
} Tr5Hair;
int tr5_random_control(Tr5Motion *w);
void tr5_hair_tick(Tr5Motion *w, const Tr5Player *p, Tr5Hair *hair);
void tr5_hair_pose_tick(Tr5Motion *w, const Tr5Player *p, Tr5Hair *h, const Tr5Matrix pose[15]);
int tr5_angle(const Tr5Motion *, int, int);
#endif
