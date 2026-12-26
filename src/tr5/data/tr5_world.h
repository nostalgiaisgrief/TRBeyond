#ifndef TR5_WORLD_H
#define TR5_WORLD_H
#include <stdint.h>

typedef struct {
    const uint8_t *data;
    uint32_t count;
} Tr5Span;
typedef struct {
    uint16_t data, box;
    uint8_t pit;
    int8_t floor;
    uint8_t sky;
    int8_t ceiling;
} Tr5Sector;
typedef struct {
    int32_t x, y, z, bottom, top, flags;
    uint16_t nx, nz;
    Tr5Sector *sectors;
    int alternate, group;
    Tr5Span portals, statics;
} Tr5Room;
typedef struct {
    uint8_t *bytes;
    Tr5Room *rooms;
    uint32_t room_count;
    Tr5Span floor_data, mesh_words, mesh_offsets, animations, states, dispatches, commands;
    Tr5Span bones, frames, models, statics, sprites, sequences, cameras, flybys, sounds;
    Tr5Span boxes, overlaps, zones, animated, textures, items, ai_markers;
    int32_t x, y, z;
    int16_t room, yaw;
} Tr5World;
int tr5_world_load(Tr5World *world, const char *path);
void tr5_world_free(Tr5World *world);
#endif
