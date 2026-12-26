#include "tr5_world.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* PC PCTomb5.exe 4a6b30 skips the three packed texture streams before
   loading the uncompressed level block. Keep offsets local to that block. */
typedef struct {
    const uint8_t *p;
    size_t left;
    int bad;
} Reader;
static uint16_t u16(const uint8_t *p) { return p[0] | (uint16_t)p[1] << 8; }
static uint32_t u32(const uint8_t *p) { return u16(p) | (uint32_t)u16(p + 2) << 16; }
static const uint8_t *take(Reader *r, size_t count, size_t stride) {
    if (r->bad || count > r->left / stride) {
        r->bad = 1;
        return NULL;
    }
    const uint8_t *p = r->p;
    r->p += count * stride;
    r->left -= count * stride;
    return p;
}
static uint32_t word(Reader *r) {
    const uint8_t *p = take(r, 1, 4);
    return p ? u32(p) : 0;
}
static Tr5Span array(Reader *r, unsigned stride) {
    uint32_t n = word(r);
    return (Tr5Span){take(r, n, stride), n};
}
static int tag(Reader *r, const char *name) {
    const uint8_t *p = take(r, 1, 4);
    return p && !memcmp(p, name, 4);
}

/* 4916c0 / 4917d0. Room pointers are relative to the end of the header. */
static int read_rooms(Tr5World *w, Reader *r) {
    word(r);
    w->room_count = word(r);
    if (!w->room_count || w->room_count > 4096)
        return 0;
    w->rooms = calloc(w->room_count, sizeof *w->rooms);
    if (!w->rooms)
        return 0;
    for (unsigned i = 0; i < w->room_count; i++) {
        if (!tag(r, "XELA"))
            return 0;
        uint32_t size = word(r);
        const uint8_t *p = take(r, size, 1);
        if (!p || size < 208)
            return 0;
        Tr5Room *room = w->rooms + i;
        room->x = (int32_t)u32(p + 20);
        room->y = (int32_t)u32(p + 24);
        room->z = (int32_t)u32(p + 28);
        room->nz = u16(p + 40);
        room->nx = u16(p + 42);
        uint32_t portals = u32(p + 4), sectors = u32(p + 8), remaining = size - 208;
        if (sectors > remaining || (size_t)room->nz * room->nx > (remaining - sectors) / 8)
            return 0;
        room->sectors = (Tr5Sector *)(p + 208 + sectors);
        room->alternate = (int16_t)u16(p + 76);
        room->group = p[53];
        if (room->alternate >= (int)w->room_count)
            return 0;
        room->bottom = (int32_t)u32(p + 32);
        room->top = (int32_t)u32(p + 36);
        room->flags = u16(p + 78);
        uint32_t offset = u32(p + 16), count = u16(p + 50);
        if (count) {
            if (offset > remaining || count > (remaining - offset) / 20)
                return 0;
            room->statics = (Tr5Span){p + 208 + offset, count};
        }
        if (portals & 1)
            continue;
        if (portals > remaining || remaining - portals < 2)
            return 0;
        const uint8_t *doors = p + 208 + portals;
        unsigned n = u16(doors);
        if (n > (remaining - portals - 2) / 32)
            return 0;
        room->portals = (Tr5Span){doors + 2, n};
        for (unsigned j = 0; j < n; j++)
            if (u16(doors + 2 + 32 * j) >= w->room_count)
                return 0;
    }
    w->floor_data = array(r, 2);
    return !r->bad;
}

static int parse(Tr5World *w, Reader *r) {
    if (!read_rooms(w, r))
        return 0;
    w->mesh_words = array(r, 2);
    w->mesh_offsets = array(r, 4);
    w->animations = array(r, 40);
    w->states = array(r, 6);
    w->dispatches = array(r, 8);
    w->commands = array(r, 2);
    w->bones = array(r, 4);
    w->frames = array(r, 2);
    w->models = array(r, 20);
    w->statics = array(r, 32);
    if (!tag(r, "SPR"))
        return 0;
    w->sprites = array(r, 16);
    w->sequences = array(r, 8);
    w->cameras = array(r, 16);
    w->flybys = array(r, 40);
    w->sounds = array(r, 16);
    w->boxes = array(r, 8);
    w->overlaps = array(r, 2);
    w->zones = (Tr5Span){take(r, w->boxes.count, 20), w->boxes.count};
    w->animated = array(r, 2);
    take(r, 1, 1);
    if (!tag(r, "TEX"))
        return 0;
    w->textures = array(r, 40);
    w->items = array(r, 24);
    w->ai_markers = array(r, 24);
    if (r->bad)
        return 0;
    int found = 0;
    for (unsigned i = 0; i < w->items.count; i++) {
        const uint8_t *p = w->items.data + i * 24;
        if (u16(p + 2) >= w->room_count)
            return 0;
        if (u16(p))
            continue;
        if (found)
            return 0;
        w->room = (int16_t)u16(p + 2);
        w->x = (int32_t)u32(p + 4);
        w->y = (int32_t)u32(p + 8);
        w->z = (int32_t)u32(p + 12);
        w->yaw = (int16_t)u16(p + 16);
        found = 1;
    }
    return found;
}

void tr5_world_free(Tr5World *world) {
    free(world->rooms);
    free(world->bytes);
    memset(world, 0, sizeof *world);
}

int tr5_world_load(Tr5World *world, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    int ok = 0;
    uint8_t header[40];
    if (fread(header, 1, 10, f) != 10 || u32(header) != 0x345254)
        goto done;
    for (int i = 0; i < 3; i++) {
        if (fread(header, 1, 8, f) != 8 || u32(header + 4) > 128 * 1024 * 1024 ||
            fseek(f, (long)u32(header + 4), SEEK_CUR))
            goto done;
    }
    if (fread(header, 1, 40, f) != 40)
        goto done;
    uint32_t size = u32(header + 32);
    if (!size || size != u32(header + 36) || size > 128 * 1024 * 1024)
        goto done;
    world->bytes = malloc(size);
    if (!world->bytes || fread(world->bytes, 1, size, f) != size)
        goto done;
    Reader r = {world->bytes, size, 0};
    ok = parse(world, &r);
done:
    fclose(f);
    if (!ok)
        tr5_world_free(world);
    return ok;
}
