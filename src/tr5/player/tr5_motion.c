#include "tr5_player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(Tr5Animation) == 40 && sizeof(Tr5Sector) == 8, "TRC record sizes");
static int16_t i16(const uint8_t *p) {
    int16_t v;
    memcpy(&v, p, 2);
    return v;
}
static uint32_t u32(const uint8_t *p) {
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}

/* 4a6506..4a663f derives the obstacle bit at load time. The TRC sector
   alone does not carry this information. */
static void mark_obstacle(const Tr5World *w, const Tr5Static *s) {
    Tr5Room *r = &w->rooms[s->room];
    int x = (s->x - r->x) >> 10, z = (s->z - r->z) >> 10;
    if ((unsigned)x >= r->nx || (unsigned)z >= r->nz)
        return;
    Tr5Sector *tile = r->sectors + x * r->nz + z;
    unsigned box = (tile->box >> 4) & 2047;
    if (box >= w->boxes.count || box == 2047 || (i16(w->boxes.data + 8 * box + 6) & 0x4000))
        return;
    int floor = tile->floor * 256;
    if (floor > s->y - s->bounds[3] + 512 || floor >= s->y - s->bounds[2])
        return;
    const int *b = s->bounds;
    if (!b[0] || !b[1] || !b[4] || !b[5] || ((b[0] ^ b[1]) < 0 && (b[4] ^ b[5]) < 0))
        tile->box |= 0x8000;
}
static int static_bounds(Tr5Motion *m, const Tr5World *w) {
    size_t count = 0;
    for (unsigned i = 0; i < w->room_count; i++)
        count += w->rooms[i].statics.count;
    m->statics = calloc(count ? count : 1, sizeof *m->statics);
    if (!m->statics)
        return 0;
    for (unsigned i = 0; i < w->room_count; i++) {
        Tr5Span instances = w->rooms[i].statics;
        for (unsigned j = 0; j < instances.count; j++) {
            const uint8_t *item = instances.data + 20 * j;
            if (!(i16(item + 16) & 1))
                continue;
            for (unsigned k = 0; k < w->statics.count; k++) {
                const uint8_t *def = w->statics.data + 32 * k;
                if (u32(def) != (uint16_t)i16(item + 18))
                    continue;
                Tr5Static *s = m->statics + m->nstatic;
                s->room = s->source_room = (int)i;
                s->instance = (int)j;
                s->object = i16(item + 18);
                s->yaw = (uint16_t)i16(item + 12);
                s->x = (int32_t)u32(item);
                s->y = (int32_t)u32(item + 4);
                s->z = (int32_t)u32(item + 8);
                int solid = 0;
                for (int b = 0; b < 6; b++) {
                    s->bounds[b] = i16(def + 18 + 2 * b);
                    solid |= s->bounds[b];
                }
                if (s->object >= 50 && s->object <= 59)
                    mark_obstacle(w, s);
                if (solid || (s->object >= 50 && s->object <= 59))
                    m->nstatic++;
                break;
            }
        }
    }
    return 1;
}

void tr5_motion_free(Tr5Motion *m) {
    free(m->animations);
    free(m->trig);
    free(m->hang_corner);
    free(m->statics);
    memset(m, 0, sizeof *m);
}

/* Borrow the level data for the simulation lifetime. Animation records need
   four-byte alignment and can start on a two-byte boundary in a TRC. */
int tr5_motion_init(Tr5Motion *m, const Tr5World *w, const char *angles) {
    if (w->animations.count <= 11 || !w->models.count || !w->frames.count)
        return 0;
    m->na = w->animations.count;
    m->animations = malloc(m->na * sizeof *m->animations);
    m->trig = malloc(16384);
    m->hang_corner = calloc(2, sizeof(int32_t));
    if (!m->animations || !m->trig || !m->hang_corner)
        goto fail;
    memcpy(m->animations, w->animations.data, m->na * sizeof *m->animations);
    m->rooms = w->rooms;
    m->nr = w->room_count;
    for (unsigned j = 0; j < m->nr; j++)
        if (m->rooms[j].nx < 3 || m->rooms[j].nz < 3)
            goto fail;
    m->floor = (uint16_t *)w->floor_data.data;
    m->nfloor = w->floor_data.count;
    m->states = (int16_t *)w->states.data;
    m->ns = w->states.count;
    m->dispatches = (int16_t *)w->dispatches.data;
    m->nd = w->dispatches.count;
    m->commands = (int16_t *)w->commands.data;
    m->nc = w->commands.count;
    m->frames = (int16_t *)w->frames.data;
    m->nf = w->frames.count;
    m->start[0] = w->x;
    m->start[1] = w->y;
    m->start[2] = w->z;
    m->start[3] = w->yaw;
    m->start[4] = w->room;
    const uint8_t *model = w->models.data;
    if (u32(model) != 0 || i16(model + 4) != 15 || w->bones.count < 56 ||
        u32(model + 8) > w->bones.count - 56)
        goto fail;
    memcpy(m->bones, w->bones.data + 4 * u32(model + 8), sizeof m->bones);
    FILE *f = fopen(angles, "rb");
    if (!f)
        goto fail;
    int ok = fread(m->trig, 16384, 1, f) == 1 && fread(m->angle_base, 32, 1, f) == 1 &&
             fread(m->atan_table, 4098, 1, f) == 1;
    fclose(f);
    if (ok && static_bounds(m, w))
        return 1;
fail:
    tr5_motion_free(m);
    return 0;
}
