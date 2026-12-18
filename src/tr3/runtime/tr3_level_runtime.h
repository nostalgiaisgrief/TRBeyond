#ifndef TR3_LEVEL_RUNTIME_H
#define TR3_LEVEL_RUNTIME_H
#include "../data/tr3_level.h"
#include "../effects/tr3_spark_type.h"
#include "../ai/actors/tr3_tony.h"
#include "../ai/actors/tr3_puna.h"
#include "tr3_campaign_state.h"
#include "../effects/tr3_kayak_wake.h"
#include "../effects/tr3_upv_effects.h"
#include "../ai/actors/tr3_bats.h"
typedef struct Tr3CourseSnapshot {int ticks,running,visible,penalty,penalty_time,targets,target_penalty,lap,lap_time,vehicle;unsigned records[2][10];} Tr3CourseSnapshot;
enum {TR3_FORWARD=1,TR3_BACK=2,TR3_LEFT=4,TR3_RIGHT=8,TR3_JUMP=16,TR3_ACTION=64,TR3_WALK=128,TR3_STEP_LEFT=1024,TR3_STEP_RIGHT=2048};
enum {TR3_LOOK=512,TR3_ROLL=4096,TR3_FLARE=0x80000,TR3_CROUCH=0x20000000,TR3_SPRINT=0x40000000};
typedef struct {int sound,room,x,y,z;unsigned flags;} Tr3HomeSound;
enum {TR3_FRAME_FOOTPRINT=100};
typedef void (*Tr3HomeSoundSink)(void *user,const Tr3HomeSound *sound,uint32_t *random);
enum {TR3_FRAME_BEGIN,TR3_FRAME_ITEM,TR3_FRAME_EFFECTS,TR3_FRAME_BEFORE_LARA,TR3_FRAME_CLEANUP,TR3_FRAME_QUAD_EXPLOSION,TR3_FRAME_GRENADE_TRAIL,TR3_FRAME_GRENADE_WATER,TR3_FRAME_HARPOON_WATER,TR3_FRAME_ROCKET_WATER,TR3_FRAME_PROJECTILE_REMOVE,TR3_FRAME_CARCASS_WATER,TR3_FRAME_ROCKET_BUBBLE,TR3_FRAME_GAS_REMOVE,TR3_FRAME_KAYAK_PADDLE,TR3_FRAME_KAYAK_SPLASH,TR3_FRAME_LARA_BURN,TR3_FRAME_DIVER_TRAIL,TR3_FRAME_UPV_BUBBLE,TR3_FRAME_BOAT_BUBBLE,TR3_FRAME_BOAT_SPLASH,TR3_FRAME_MINES_BURN,TR3_FRAME_LARA_GREEN_BURN};
typedef struct Tr3Home {
    Tr3Level *level;
    int x,y,z,room,yaw,turn,state,goal,animation,frame;
    int eye[3],target[3],camera_room,camera_key[6],ideal[3],roll;
    int speed,fall,gravity,run_jump,ledge,fall_angle,deflected;
    int sprint_energy,water,pitch,dive_count,swim_angle,can_climb,jump_velocity,drop_angle,ladder_side,monkey_side;
    int ideal_room,camera_pitch,camera_roll,camera_blocked;
    int hands_busy;
    int switch_track;
    int motion_angle,motion_valid;
    int head_yaw,head_pitch,torso_yaw,torso_pitch,looking;
    int sound_count,sounds[16];
    int look_key[7],look_eye[3],look_target[3],look_room,look_cached;
    int air,health;
    int bubble_events;
    int bubble_points[4][4];
    int slide_angle; /* Original retained downhill direction at 4c725c. */
    int keep_crouched; /* Lara flag 0x20, retained while crawling. */
    int camera_control[5],camera_control_valid,camera_last_look;
    int camera_pose[5];
    unsigned sound_flags[16];
    Tr3HomeSoundSink sound_sink;
    void *sound_user;
    uint32_t sound_random;
    void (*bubble_sink)(void *user,const int point[4],int count,uint32_t *random);
    void (*water_sink)(void *user,const struct Tr3Home *home,int entry,uint32_t *random);
    void (*before_camera)(void *user);
    void (*frame_sink)(void *user,struct Tr3Home *home,int phase,int item,uint32_t *random);
    uint32_t draw_random;
    void (*light_sink)(void *user,const int light[7]);
    void (*spark_sink)(void *user,const Tr3Spark *sparks,int count);
    int look_permitted;
    int burning,hit;
    int poison;
} Tr3Home;
void tr3_home_shiva_pose(Tr3Home *home,unsigned index,int out[5]);
void tr3_home_explosion(Tr3Home *home,int x,int y,int z,int extra,int dynamic,int underwater,int room);
void tr3_home_shiva_explosion(Tr3Home *home,int x,int y,int z,int extra,int dynamic);
int tr3_home_flare_pose(const Tr3Home *home,int out[4]);
int tr3_home_flare_lights(const Tr3Home *home,const int (**out)[7]);
const Tr3Puna *tr3_home_puna_state(const Tr3Home *h);
Tr3Puna *tr3_home_puna_draw(Tr3Home *h,unsigned index);
unsigned tr3_home_item_count(const Tr3Home *home);
int tr3_home_flare_burning(const Tr3Home *home);
int tr3_home_inventory_count(const Tr3Home *home,int object);
int tr3_home_inventory_select(Tr3Home *home,int object);
int tr3_home_inventory_requested(const Tr3Home *home);
void tr3_home_inventory_cancel(Tr3Home *home);
int tr3_home_music(Tr3Home *h,int resume);
int tr3_home_flipped(const Tr3Home *h);
void tr3_home_set_perspective(Tr3Home *home,int perspective);
int tr3_home_completed(const Tr3Home *home);
unsigned tr3_home_regions(const Tr3Home *home);
void tr3_home_set_regions(Tr3Home *home,unsigned flags);
void tr3_home_set_start_music(Tr3Home *home,int track);
int tr3_home_cinematic_init(Tr3Home *home,Tr3Level *level,int angle);
int tr3_home_cinematic_step(Tr3Home *home,int frame,int lens[2]);
void tr3_home_statistics(const Tr3Home *home,Tr3Statistics *out);
void tr3_home_carry(const Tr3Home *home,Tr3Carry *out);
void tr3_home_restore_carry(Tr3Home *home,const Tr3Carry *carry,int campaign);
int tr3_home_hit_pose(const Tr3Home *home,int *animation,int *frame);
int tr3_home_weapon_ammo(const Tr3Home *home);
typedef struct {
    int object,room,x,y,z,yaw,state,goal,animation,frame,timer,flags,status,active,once,open,other_room;
    const uint8_t *door_sectors[4];
    int visual_active;
    int health,pitch,roll,required,age,item_flags[4],hit;
    int speed,fall,gravity,touch,box,floor,sound_count,sounds[8];
    unsigned room_order;
    unsigned active_order;
    int linked_room;
    int after_death;
} Tr3HomeItem;
void tr3_home_tony_rings(Tr3Home *h);
const Tr3TonyRing *tr3_home_sophia_rings(Tr3Home *h,int charge);
int tr3_home_electrocuted(const Tr3Home *h);
int tr3_home_sophia_electric(Tr3Home *h,int layer,int points[62][3],int colour[62]);
int tr3_home_sophia_bolt_mesh(const Tr3HomeItem *p,int points[18][3],int shades[6]);
void tr3_home_tony_pose(Tr3Home *h,unsigned index,int out[3]);
void tr3_home_tony_point(Tr3Home *h,unsigned index,int joint,int out[3]);
void tr3_home_cleaner_point(Tr3Home *h,unsigned index,int node,int out[3]);
void tr3_home_thug_point(Tr3Home *h,unsigned index,int out[3]);
Tr3Tony *tr3_home_tony(Tr3Home *h);
void tr3_home_tony_fire(Tr3Home *h,int type,const int point[3],int room,int yaw,int speed);
void tr3_home_object_point(const Tr3HomeItem *item,int point[3]);
unsigned tr3_home_lara_mesh_mask(const Tr3Home *home);
int tr3_home_kayak_paddle(const Tr3Home *home);
const Tr3UpvWakes *tr3_home_upv_wakes(const Tr3Home *home);
const Tr3KayakWakes *tr3_home_kayak_wakes(const Tr3Home *home);
const Tr3Bat *tr3_home_bats(const Tr3Home *home);
int tr3_home_enable_world(Tr3Home *home);
void tr3_home_start_jungle(Tr3Home *home);
int tr3_home_back_gun(const Tr3Home *home,int out[12]);
int tr3_home_gun_type(const Tr3Home *home);
int tr3_home_gun_pose(const Tr3Home *home,int arm,int out[9]);
int tr3_home_impact_sparks(const Tr3Home *home,const Tr3Spark **out);
typedef struct {int x,y,z;int16_t pitch,yaw,roll,room,object,next,active,speed,fall,frame,bounces,shade,direction,pad;} Tr3GunShell;
int tr3_home_gun_shells(const Tr3Home *home,const Tr3GunShell **out,const uint8_t **alive);
int tr3_home_gun_light(const Tr3Home *home,int out[7]);
void tr3_home_set_sound_sink(Tr3Home *home,Tr3HomeSoundSink sink,void *user);
uint32_t *tr3_home_sound_random(Tr3Home *home);
uint32_t *tr3_home_draw_random(Tr3Home *home);
void *tr3_home_effect_slots(Tr3Home *home);
void *tr3_home_effect_records(Tr3Home *home);
int tr3_home_world_sounds(const Tr3Home *home,const Tr3HomeSound **out);
const Tr3HomeItem *tr3_home_item(const Tr3Home *home,unsigned index);
void tr3_home_coastal_pose(const Tr3Home *home,unsigned index,int out[4]);
int tr3_home_monkey_pose(const Tr3Home *home,unsigned index,int out[3]);
int tr3_home_init(Tr3Home *home,Tr3Level *level);
void tr3_home_step(Tr3Home *home,unsigned keys);
int tr3_home_rain_outside(void *user,int x,int y,int z,int *last_room);
const uint8_t *tr3_home_frame(const Tr3Home *home);
int tr3_home_floor(const Tr3Home *home,int x,int y,int z);
int tr3_home_ceiling(const Tr3Home *home,int x,int y,int z);
void tr3_home_visual_joint(const Tr3Home *home,int joint,int nearest,int out[12]);
int tr3_home_footprint(const Tr3Home *home,int foot,int point[3]);
int tr3_home_ps1_outside(void *user,int x,int y,int z,int *last_room);
int tr3_home_visual_room(const Tr3Home *home,int x,int y,int z);
int tr3_home_water_height(const Tr3Home *home);
int tr3_home_camera_shot(const Tr3Home *home);
void tr3_home_reset_camera(Tr3Home *home);
int tr3_home_course(const Tr3Home *home,Tr3CourseSnapshot *out);
void tr3_home_set_records(Tr3Home *home,const unsigned records[2][10]);
typedef struct {int xyz[3][3],colour,flip,sprite,room;} Tr3FishTriangle;
int tr3_home_fish(const Tr3Home *home,unsigned item,Tr3FishTriangle out[24]);
int tr3_home_frame_bound(const Tr3Home *home,int offset);

int tr3_save_info(const char *path);
int tr3_save_write(const char *path,int index,const Tr3Home *home,const void *extra,size_t extra_size);
int tr3_save_load(const char *path,int index,Tr3Home *home,void *extra,size_t extra_size);
typedef struct {int position[3];uint8_t colour[3],start;} Tr3LaserVertex;
int tr3_home_security_barrel(const Tr3Home *home);
int tr3_home_security_laser(Tr3Home *h,unsigned index,Tr3LaserVertex out[231]);
int tr3_home_exposure(const Tr3Home *home);

void tr3_home_mines_point(Tr3Home *h,unsigned index,int out[3]);
int tr3_home_minecart_pick(Tr3Home *h);
void tr3_home_tinnos_point(Tr3Home *h,unsigned index,int out[3]);
void tr3_home_corpse_blood(Tr3Home *h,unsigned index);
#endif
