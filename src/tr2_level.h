#ifndef TR2_LEVEL_H
#define TR2_LEVEL_H
#include <stdint.h>
#include <stddef.h>

enum { TR2_AUTOSAVE=1, TR2_CONSISTENT_WEAPONS=2, TR2_3D_PICKUPS=4, TR2_SKIP_STATS=8, TR2_SHOW_LEVEL_NAME=16, TR2_INVINCIBLE=32, TR2_INFINITE_AMMO=64, TR2_INFINITE_FLARES=128, TR2_INFINITE_FLARE_DURATION=256, TR2_NO_ENEMIES=2048, TR2_DOUBLE_JUMP_SWIM=4096, TR2_GUN_POWER_SHIFT=9, TR2_GUN_POWER_MASK=3u<<TR2_GUN_POWER_SHIFT };
enum { TR2_CLIMB_ANYTHING=8192 };
typedef struct { uint32_t options; int32_t sidearm,last_drawn,switch_pending,campaign_home; int32_t swim_override,swim_jump_held,swim_tap_ticks; } Tr2Customisation;

typedef struct { const uint8_t *data; uint32_t count; } Tr2Span;
/* Runtime active list and remembered AI targets. Kept outside legacy snapshot
   structs; save version 8 stores these integer indices in an extension. */
/* data contains count next-links, count target indices, count membership bits. */
typedef struct {int head,begun;uint32_t count;int data[];} Tr2AiState;
typedef struct {
    int32_t x,z,bottom,top;
    Tr2Span vertices,quads,triangles,sprites,portals,sectors,lights,statics;
    uint16_t nz,nx,flags;
    int16_t ambient,ambient2,light_mode,alternate;
} Tr2Room;
typedef struct Tr2Level {
    uint8_t *bytes;
    size_t size,parsed;
    uint32_t tile_count,room_count;
    const uint8_t *palette,*palette16,*tiles16;
    Tr2Room *rooms;
    Tr2Span floors,mesh_data,mesh_offsets,animations,changes,ranges,commands,trees,frames;
    Tr2Span models,statics,textures,sprites,sequences,cameras,sounds,boxes,overlaps,zones;
    Tr2Span animated_textures,items,sound_details,sample_indices;
    const uint8_t *sound_map;
    int lara;
    int object_floors;
    void *world;
    Tr2Span cinematic;
    int sunset;
    int listener_room;
    Tr2Customisation custom;
    struct Tr2Level *weapon_donor;
    uint8_t water_tint[3],water_tint_authored;
    int transparency_profile,reflection_profile;
    uint8_t *texture_cutout_bounds;
    /* Transient request, outside the saved world/actor layouts. Action control
       selects it before animation; CalculateCamera consumes it afterwards. */
    int camera_control_valid,camera_control_state,camera_control_extra,camera_control_water,camera_control_vehicle;
    Tr2AiState *ai;
    int cinematic_room_reset;
    int golden_mask; /* Prepared campaign metadata; not a save layout field. */
} Tr2Level;

uint16_t tr2_u16(const uint8_t *p);
int16_t tr2_i16(const uint8_t *p);
uint32_t tr2_u32(const uint8_t *p);
int32_t tr2_i32(const uint8_t *p);
Tr2Level *tr2_load(const char *path,char *error,size_t cap);
void tr2_free(Tr2Level *level);
const uint8_t *tr2_model(const Tr2Level *level,uint32_t id);
const uint8_t *tr2_model_static_frame(const Tr2Level *level,uint32_t id);
static inline const Tr2Level *tr2_weapon_assets(const Tr2Level *level,int model){
    return level->weapon_donor && !tr2_model(level,model)?level->weapon_donor:level;
}
int tr2_validate(const Tr2Level *level,char *error,size_t cap);
#endif
