#include "tr5_player_internal.h"
#include "../objects/tr5_objects.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

int tr5_floor_shape(int t) { return t == 2 || t == 7 || t == 8 || (t >= 11 && t <= 14); }
int tr5_ceiling_shape(int t) { return t == 3 || t == 9 || t == 10 || (t >= 15 && t <= 18); }
uint16_t tr5_word(const Tr5Motion *w, unsigned i) { return i < w->nfloor ? w->floor[i] : 0x8000; }
static unsigned ceiling_index(const Tr5Motion *w, const Tr5Sector *s) {
    unsigned i = s->data;
    if (!i)
        return 0;
    uint16_t h = tr5_word(w, i);
    if (tr5_floor_shape(h & 31)) {
        if (h & 0x8000)
            return 0;
        i += 2;
    }
    return i;
}
/* GetDoor 0x417c00; floor/ceiling shape records precede horizontal portals. */
int tr5_door(const Tr5Motion *w, const Tr5Sector *s) {
    unsigned i = ceiling_index(w, s);
    if (!i)
        return 255;
    uint16_t h = tr5_word(w, i);
    if (tr5_ceiling_shape(h & 31)) {
        if (h & 0x8000)
            return 255;
        i += 2;
        h = tr5_word(w, i);
    }
    return (h & 31) == 1 ? tr5_word(w, i + 1) : 255;
}
/* No-collision triangle tests (TR4 candidate, covered by TR5 query comparisons). */
int tr5_triangle_portal(const Tr5Motion *w, const Tr5Sector *s, int x, int z, int ceiling) {
    unsigned i = ceiling ? ceiling_index(w, s) : s->data;
    if (!i)
        return 0;
    int t = (tr5_word(w, i) & 31) - (ceiling ? 4 : 0);
    x &= 1023;
    z &= 1023;
    if (t < 11 || t > 14)
        return 0;
    int open = t == 11 ? x <= 1024 - z : t == 12 ? x > 1024 - z : t == 13 ? x <= z : x > z;
    return open ? -1 : 1;
}
Tr5Sector *tr5_sector_at(const Tr5Motion *w, int room, int x, int z, int edge, int *index) {
    if (room < 0 || (uint32_t)room >= w->nr)
        return NULL;
    Tr5Room *r = &w->rooms[room];
    int xi = (x - r->x) >> 10, zi = (z - r->z) >> 10;
    if (edge) {
        if (zi <= 0) {
            zi = 0;
            xi = clamp(xi, 1, r->nx - 2);
        } else if (zi >= r->nz - 1) {
            zi = r->nz - 1;
            xi = clamp(xi, 1, r->nx - 2);
        } else
            xi = clamp(xi, 0, r->nx - 1);
    }
    if (xi < 0 || xi >= r->nx || zi < 0 || zi >= r->nz)
        return NULL;
    *index = xi * r->nz + zi;
    return &r->sectors[*index];
}
static int sign5(int v) {
    v &= 31;
    return (v & 16) ? v - 32 : v;
}
unsigned tr5_floor_data(const Tr5Motion *w, const Tr5Sector *s, int x, int z) {
    int index;
    for (unsigned n = 0; s && n < w->nr && s->pit != 255; n++) {
        if (tr5_triangle_portal(w, s, x, z, 0) == 1)
            break;
        s = tr5_sector_at(w, s->pit, x, z, 0, &index);
    }
    return s && s->data < w->nfloor ? s->data : 0;
}
static int height_at(const Tr5Motion *w, const Tr5Sector *s, int x, int z, int ceiling, int *tx, int *tz,
                     int *type) {
    for (uint32_t guard = 0; guard < w->nr; guard++) {
        int dest = ceiling ? s->sky : s->pit;
        if (dest == 255 || tr5_triangle_portal(w, s, x, z, ceiling) == 1)
            break;
        int index;
        const Tr5Sector *next = tr5_sector_at(w, dest, x, z, 0, &index);
        if (!next)
            return TR5_NO_HEIGHT;
        s = next;
    }
    int h = (ceiling ? s->ceiling : s->floor) * 256;
    if (h == TR5_NO_HEIGHT)
        return h;
    unsigned i = ceiling ? ceiling_index(w, s) : s->data;
    if (!i)
        return h;
    uint16_t header = tr5_word(w, i);
    int t = header & 31, v = tr5_word(w, i + 1), a = 0, b = 0, kind = 0;
    if (!ceiling) {
        if (t == 2) {
            a = (int8_t)(v >> 8);
            b = (int8_t)v;
            kind = abs(a) > 2 || abs(b) > 2 ? 2 : 1;
        } else if (tr5_floor_shape(t)) {
            int c0 = v & 15, c1 = (v >> 4) & 15, c2 = (v >> 8) & 15, c3 = (v >> 12) & 15;
            int first =
                (t == 7 || t == 11 || t == 12) ? (x & 1023) <= 1024 - (z & 1023) : (x & 1023) <= (z & 1023);
            h += sign5(header >> (first ? 10 : 5)) * 256;
            if (t == 7 || t == 11 || t == 12) {
                if (first) {
                    a = c2 - c1;
                    b = c0 - c1;
                } else {
                    a = c3 - c0;
                    b = c3 - c2;
                }
            } else {
                if (first) {
                    a = c2 - c1;
                    b = c3 - c2;
                } else {
                    a = c3 - c0;
                    b = c0 - c1;
                }
            }
            kind = abs(a) > 2 || abs(b) > 2 ? 3 : 4;
        }
        h += a < 0 ? -((a * (z & 1023)) >> 2) : ((a * ((~z) & 1023)) >> 2);
        h += b < 0 ? -((b * (x & 1023)) >> 2) : ((b * ((~x) & 1023)) >> 2);
    } else {
        if (t == 3) {
            a = (int8_t)(v >> 8);
            b = (int8_t)v;
        } else if (tr5_ceiling_shape(t)) {
            int c0 = -(v & 15), c1 = -((v >> 4) & 15), c2 = -((v >> 8) & 15), c3 = -((v >> 12) & 15);
            int first =
                (t == 9 || t == 15 || t == 16) ? (x & 1023) <= 1024 - (z & 1023) : (x & 1023) <= (z & 1023);
            h += sign5(header >> (first ? 10 : 5)) * 256;
            if (t == 9 || t == 15 || t == 16) {
                if (first) {
                    a = c2 - c1;
                    b = c3 - c2;
                } else {
                    a = c3 - c0;
                    b = c0 - c1;
                }
            } else {
                if (first) {
                    a = c2 - c1;
                    b = c0 - c1;
                } else {
                    a = c3 - c0;
                    b = c3 - c2;
                }
            }
        }
        h += a < 0 ? ((a * (z & 1023)) >> 2) : -((a * ((~z) & 1023)) >> 2);
        h += b >= 0 ? -((b * (x & 1023)) >> 2) : ((b * ((~x) & 1023)) >> 2);
    }
    if (tx)
        *tx = b;
    if (tz)
        *tz = a;
    if (type)
        *type = kind;
    return h;
}
Tr5Query tr5_query(const Tr5Motion *w, int room, int x, int y, int z) {
    Tr5Query q = {room, -1, TR5_NO_HEIGHT, TR5_NO_HEIGHT, 0, 0, 0, 0};
    const Tr5Sector *s = NULL;
    for (uint32_t guard = 0; guard < w->nr; guard++) {
        s = tr5_sector_at(w, room, x, z, 1, &q.sector);
        if (!s)
            return q;
        int next = tr5_door(w, s);
        if (next == 255)
            break;
        room = next;
        if (guard + 1 == w->nr)
            return q;
    }
    if (!s)
        return q;
    int down = y >= s->floor * 256;
    for (uint32_t guard = 0; guard < w->nr; guard++) {
        int next = down ? s->pit : s->sky;
        if (next == 255 || (!down && y >= s->ceiling * 256) || (down && y < s->floor * 256))
            break;
        int t = tr5_triangle_portal(w, s, x, z, !down);
        if (t == 1)
            break;
        if (t == -1 && (down ? y < w->rooms[room].bottom : y >= w->rooms[room].top))
            break;
        const Tr5Sector *ns = tr5_sector_at(w, next, x, z, 0, &q.sector);
        if (!ns)
            return q;
        room = next;
        s = ns;
    }
    q.room = room;
    q.floor = height_at(w, s, x, z, 0, &q.tilt_x, &q.tilt_z, &q.type);
    q.ceiling = height_at(w, s, x, z, 1, NULL, NULL, NULL);
    /* Flat bridge (465350/465390) and tile (489910/489980) callbacks belong to the trigger on the lowest
       sector in a room stack, even when queried from the room above. */
    if (w->objects && w->objects->platforms) {
        unsigned data = tr5_floor_data(w, s, x, z);
        const Tr5Item *tile = w->objects->platforms[data];
        if (tile && !tile->hidden &&
            (tile->object == 448 || ((tile->pose.x >> 10) == (x >> 10) && (tile->pose.z >> 10) == (z >> 10)))) {
            if (y <= tile->pose.y) {
                q.floor = tile->pose.y;
                q.tilt_x = q.tilt_z = q.type = 0;
            } else
                q.ceiling = tile->pose.y + 256;
        }
    }
    q.valid = q.floor != TR5_NO_HEIGHT && q.ceiling != TR5_NO_HEIGHT;
    return q;
}
