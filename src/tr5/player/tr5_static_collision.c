#include "tr5_player_internal.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

static int portal_room(const Tr5Room *r, unsigned i) {
    const uint8_t *v = r->portals.data + i * 32;
    return v[0] + 256 * v[1];
}
/* TestBoundsCollideStatic 0x412de0 and ItemPushLaraStatic 0x412f20. */
int tr5_best_bound(const Tr5Motion *w, const Tr5Player *p, int component) {
    const Tr5Animation *a = &w->animations[p->animation];
    int frame = p->frame - a->base, index = frame / a->rate, rem = frame % a->rate, span = a->rate;
    if ((index + 1) * span > a->end)
        span = a->end - index * a->rate;
    if (rem > (span >> 1))
        index++;
    return w->frames[a->offset / 2 + index * a->size + component];
}
int tr5_static_overlap(const Tr5Motion *w, const Tr5Player *p, const Tr5Static *s, int radius) {
    int any = 0;
    for (int i = 0; i < 6; i++)
        any |= s->bounds[i];
    if (!any)
        return 0;
    if (s->y + s->bounds[3] <= p->y + tr5_best_bound(w, p, 2) ||
        s->y + s->bounds[2] >= p->y + tr5_best_bound(w, p, 3))
        return 0;
    int sn = tr5_sin(w, s->yaw), cs = tr5_cos(w, s->yaw), dx = p->x - s->x, dz = p->z - s->z;
    int x = (dx * cs - dz * sn) >> 14, z = (dx * sn + dz * cs) >> 14;
    return x >= s->bounds[0] - radius && x <= s->bounds[1] + radius && z >= s->bounds[4] - radius &&
           z <= s->bounds[5] + radius;
}
int tr5_angle(const Tr5Motion *w, int x, int z) {
    if (!x && !z)
        return 0;
    int octant = 0;
    if (x < 0) {
        octant = 4;
        x = -x;
    }
    if (z < 0) {
        octant += 2;
        z = -z;
    }
    if (z > x) {
        int t = x;
        x = z;
        z = t;
        octant++;
    }
    while (z > 32767) {
        z >>= 1;
        x >>= 1;
    }
    int angle = w->angle_base[octant] + w->atan_table[(z << 11) / x];
    return (uint16_t)abs(angle);
}
int tr5_static_push(const Tr5Motion *w, Tr5Player *p, Tr5Player *old, const Tr5Static *s, int radius) {
    int dx = p->x - s->x, dz = p->z - s->z;
    if (abs(dx) > 4608 || abs(dz) > 4608)
        return 0;
    int sn = tr5_sin(w, s->yaw), cs = tr5_cos(w, s->yaw), x = (dx * cs - dz * sn) >> 14,
        z = (dx * sn + dz * cs) >> 14;
    int xmin = s->bounds[0] - radius, xmax = s->bounds[1] + radius, zmin = s->bounds[4] - radius,
        zmax = s->bounds[5] + radius;
    if (x <= xmin || x >= xmax || z <= zmin || z >= zmax)
        return 0;
    int l = x - xmin, r = xmax - x, f = zmax - z, b = z - zmin;
    if (l <= r && l <= f && l <= b)
        x = xmin;
    else if (r <= l && r <= f && r <= b)
        x = xmax;
    else if (f <= l && f <= r && f <= b)
        z = zmax;
    else
        z = zmin;
    p->x = s->x + ((x * cs + z * sn) >> 14);
    p->z = s->z + ((z * cs - x * sn) >> 14);
    int16_t angle = p->move_angle;
    p->move_angle = (int16_t)tr5_angle(w, p->z - old->z, p->x - old->x);
    Tr5Contact c = tr5_contact(w, p, old, 762, 32512, -384, 0, 1);
    p->move_angle = angle;
    if (c.type) {
        p->x = old->x;
        p->z = old->z;
    } else {
        old->x = p->x;
        old->y = p->y;
        old->z = p->z;
        Tr5Query q = tr5_query(w, p->room, p->x, p->y - 10, p->z);
        p->room = (int16_t)q.room;
    }
    return 1;
}
void tr5_static_collisions(const Tr5Motion *w, Tr5Player *p, Tr5Player *old) {
    if (p->room < 0 || (unsigned)p->room >= w->nr)
        return;
    const Tr5Room *r = &w->rooms[p->room];
    /* 0x4121d4 preserves current-room then portal order, suppressing duplicates.
       Pushes update the rollback position, so sorting by room number changes motion. */
    for (uint32_t j = 0; j <= r->portals.count; j++) {
        int room = j ? portal_room(r, j - 1) : p->room, duplicate = 0;
        if (j && room == p->room)
            continue;
        for (uint32_t k = 0; k + 1 < j; k++)
            if (portal_room(r, k) == room)
                duplicate = 1;
        if (duplicate)
            continue;
        for (uint32_t i = 0; i < w->nstatic; i++) {
            const Tr5Static *s = &w->statics[i];
            if (s->broken || s->room != room || abs(p->x - s->x) >= 3072 || abs(p->y - s->y) >= 3072 ||
                abs(p->z - s->z) >= 3072)
                continue;
            if (tr5_static_overlap(w, p, s, 100))
                p->blocked |= tr5_static_push(w, p, old, s, 100);
        }
    }
}
