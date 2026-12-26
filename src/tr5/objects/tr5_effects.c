#include "tr5_objects_internal.h"
#include "../ai/tr5_creature.h"
#include "../player/tr5_combat.h"
#include <stdlib.h>
#include <math.h>

/* 43c6c0 and 46b590. Use two points on the firing mesh, before CreatureJoint
   updates the aim for the next frame. */
void tr5_launch_missile(Tr5Motion *w, const Tr5Item *i) {
    int statue = i->object == TR5_STATUE, from[3], to[3];
    if (statue) {
        if (!tr5_actor_point(w, i, 14, -48, 48, 450, from) || !tr5_actor_point(w, i, 14, -48, 48, 1024, to))
            return;
    } else {
        if (!tr5_actor_point(w, i, 10, 0, 144, 40, from) || !tr5_actor_point(w, i, 10, 0, 1024, 40, to))
            return;
    }
    Tr5Query q = tr5_query(w, i->pose.room, from[0], from[1], from[2]);
    for (int n = 0; n < TR5_MAX_MISSILES; n++) {
        Tr5Missile *m = w->objects->missiles + n;
        if (m->active)
            continue;
        *m = (Tr5Missile){.active = 1,
                          .type = statue,
                          .room = q.valid ? q.room : i->pose.room,
                          .x = from[0],
                          .y = from[1],
                          .z = from[2]};
        tr5_vector_angles(w, to[0] - from[0], to[1] - from[1], to[2] - from[2], &m->yaw, &m->pitch);
        if (!statue)
            m->y -= 32 + (tr5_random_control(w) & 63);
        m->speed = 64 + (tr5_random_control(w) & 31);
        return;
    }
}
/* PC 431e70. Retain the original unsigned angle comparisons, including
   use of target yaw in the wrapped pitch branch at 431fb2. */
void tr5_missile_step(const Tr5Motion *w, Tr5Missile *m, const Tr5Player *p) {
    if (m->speed < 192) {
        int16_t yaw, pitch;
        tr5_vector_angles(w, p->x - m->x, p->y - m->y - 256, p->z - m->z, &yaw, &pitch);
        int dx = (uint16_t)yaw - (uint16_t)m->yaw, dy = (uint16_t)pitch - (uint16_t)m->pitch;
        if (abs(dx) > 32768)
            dx = -dx;
        if (abs(dy) > 32768)
            dy = (uint16_t)m->pitch - (uint16_t)yaw;
        int limit = m->type ? 384 : 256;
        m->speed++;
        m->yaw = (int16_t)(m->yaw + clamp(dx >> 3, -limit, limit));
        m->pitch = (int16_t)(m->pitch + clamp(dy >> 3, -limit, limit));
    }
    m->roll = (int16_t)(m->roll + m->speed * (m->type ? 16 : 32));
    int speed = mul_shift(m->speed, tr5_cos(w, m->pitch), 14);
    m->x += mul_shift(speed, tr5_sin(w, m->yaw), 14);
    m->z += mul_shift(speed, tr5_cos(w, m->yaw), 14);
    m->y += mul_shift(m->speed, tr5_sin(w, -m->pitch), 14);
}
/* 4827e0. Until the blood renderer is available preserve its control draws. */
void tr5_blood_rng(Tr5Motion *w, int droplets) {
    for (int k = 0; k < droplets * 13; k++)
        tr5_random_control(w);
}
void tr5_impact(Tr5Objects *o, int x, int y, int z, int kind) {
    o->impacts[o->next_impact++ % TR5_MAX_IMPACTS] = (Tr5Impact){x, y, z, 8, kind};
}
int tr5_missile_near(const Tr5Motion *w, const Tr5Player *p, const Tr5Missile *m, int radius) {
    int x = m->x - p->x, y = m->y - p->y, z = m->z - p->z;
    return abs(x) <= radius && abs(z) <= radius && x * x + z * z <= radius * radius && abs(y) <= 3072 &&
           y >= tr5_best_bound(w, p, 2) && y <= tr5_best_bound(w, p, 3) + 100;
}
/* 484670 / 4849a0. Both edges use the old speed, damage uses the new one. */
void tr5_wave(Tr5Objects *o, int x, int y, int z, int inner, int outer, int speed, int ticks, int flags,
              int colour) {
    for (int n = 0; n < 16; n++)
        if (!o->waves[n].ticks) {
            o->waves[n] = (Tr5Wave){x, y, z, inner, outer, speed, ticks, flags, colour};
            return;
        }
}
static void wave_tick(Tr5Motion *w, Tr5Player *p, Tr5Wave *a) {
    if (!a->ticks || !--a->ticks)
        return;
    a->outer += a->speed;
    a->inner += a->speed >> 1;
    a->speed -= a->speed >> 4;
    if (!a->flags || p->health <= 0)
        return;
    double dx = p->x - a->x, dz = p->z - a->z;
    int d = (int)sqrt(dx * dx + dz * dz);
    if (d > a->inner && d < a->outer && a->y > p->y + tr5_frame_bound(w, p, 2) &&
        a->y < p->y + tr5_frame_bound(w, p, 3) + 256)
        p->health -= a->speed >> (a->flags == 2 ? 3 : 2);
}
static void explode(Tr5Objects *o, int x, int y, int z, int type, int wall) {
    tr5_impact(o, x, y, z, type);
    if (type) {
        tr5_wave(o, x, y - 64, z, 48, 256, 64, 24, 1, 0x008040);
        tr5_wave(o, x, y - 192, z, 48, 240, 48, 24, 1, 0x008040);
    } else
        tr5_wave(o, x, y, z, 48, 240, 48, 24, wall ? 2 : 0, 0x806000);
}
void tr5_effects_tick(Tr5Motion *w, Tr5Player *p) {
    Tr5Objects *o = w->objects;
    for (int j = 0; j < 16; j++)
        wave_tick(w, p, o->waves + j);
    for (int j = 0; j < TR5_MAX_IMPACTS; j++)
        if (o->impacts[j].ticks)
            o->impacts[j].ticks--;
    if (o->burning) {
        int water = tr5_water_height(w, p->room, p->x, p->z);
        if (water != TR5_NO_HEIGHT && p->y > water)
            o->burning = 0;
        else if (p->health > 0) {
            p->health -= 7;
            tr5_impact(o, p->x, p->y - 360, p->z, 0);
        }
    }
    for (int n = 0; n < TR5_MAX_MISSILES; n++) {
        Tr5Missile *m = o->missiles + n;
        if (!m->active || m->type >= 144)
            continue;
        int x = m->x, y = m->y, z = m->z;
        tr5_missile_step(w, m, p);
        Tr5Query q = tr5_query(w, m->room, m->x, m->y, m->z);
        if (!q.valid || m->y >= q.floor || m->y <= q.ceiling) {
            explode(o, x, y, z, m->type, 1);
            m->active = 0;
            continue;
        }
        m->room = (int16_t)q.room;
        if (!tr5_missile_near(w, p, m, 200))
            continue;
        if (m->type)
            p->health -= 200;
        else if (p->health < 500)
            o->burning = 1;
        else
            p->health -= 300;
        explode(o, m->x, m->y, m->z, m->type, 0);
        m->active = 0;
    }
}
/* 4677db..4678fb: trace the weapon line another half length beyond Lara.
   PC uses the rotated collision box, including zero-thickness panes. */
static double entry(const Tr5Motion *w, const Tr5Static *s, Tr5Point a, Tr5Point b) {
    double sn = tr5_sin(w, s->yaw) / 16384., cs = tr5_cos(w, s->yaw) / 16384.;
    double x = a.x - s->x, z = a.z - s->z, dx = b.x - a.x, dz = b.z - a.z;
    double start[] = {x * cs - z * sn, a.y - s->y, x * sn + z * cs},
           dir[] = {dx * cs - dz * sn, b.y - a.y, dx * sn + dz * cs};
    double lo = 0, hi = 1;
    for (int k = 0; k < 3; k++) {
        double u = s->bounds[k * 2] - start[k], v = s->bounds[k * 2 + 1] - start[k];
        if (!dir[k]) {
            if (u > 0 || v < 0)
                return 2;
            continue;
        }
        u /= dir[k];
        v /= dir[k];
        if (u > v) {
            double temp = u;
            u = v;
            v = temp;
        }
        if (u > lo)
            lo = u;
        if (v < hi)
            hi = v;
        if (lo > hi)
            return 2;
    }
    return lo;
}
void tr5_shot_scenery(Tr5Motion *w, Tr5Player *p, const Tr5Player *gun) {
    Tr5Point a = {gun->x, gun->y - 768, gun->z, gun->room};
    Tr5Point b = {p->x + ((p->x - gun->x) >> 1), p->y - 768 + ((p->y - gun->y) >> 1),
                  p->z + ((p->z - gun->z) >> 1), p->room};
    Tr5LosRooms path = {0};
    tr5_weapon_los(w, a, &b, &path);
    tr5_hit_scenery(w, a, b, &path, 2);
}
/* 41925d / 41a2aa. Both weapon paths use the nearest static in the rooms crossed by the ray.
   A solid in front of a pane must prevent hitting the pane behind it. */
Tr5Static *tr5_nearest_static(const Tr5Motion *w, Tr5Point a, Tr5Point b, const Tr5LosRooms *path, double limit) {
    Tr5Static *best = NULL;
    double near_t = limit;
    for (unsigned j = 0; j < w->nstatic; j++) {
        Tr5Static *s = w->statics + j;
        if (s->broken)
            continue;
        int in_path = s->room == a.room;
        for (int k = 0; !in_path && k < path->count; k++)
            in_path = path->rooms[k] == s->room;
        if (!in_path)
            continue;
        double t = entry(w, s, a, b);
        if (t < near_t) {
            best = s;
            near_t = t;
        }
    }
    return best;
}
int tr5_hit_scenery(Tr5Motion *w, Tr5Point a, Tr5Point b, const Tr5LosRooms *path, double limit) {
    Tr5Static *best = tr5_nearest_static(w, a, b, path, limit);
    if (!best)
        return 0;
    if (best->object >= 50 && best->object < 58) {
        best->broken = 1;
        tr5_impact(w->objects, best->x, best->y, best->z, 2);
        w->objects->shattered[w->objects->nshattered++] = best;
    }
    return 1;
}
/* 414f44. Process in reverse order after Lara's own floor trigger. */
void tr5_shattered_triggers(Tr5Motion *w, Tr5Player *p) {
    while (w->objects->nshattered) {
        Tr5Static *best = w->objects->shattered[--w->objects->nshattered];
        Tr5Query q = tr5_query(w, best->room, best->x, best->y, best->z);
        if (q.valid && q.sector >= 0) {
            Tr5Sector *s = w->rooms[q.room].sectors + q.sector;
            tr5_trigger_heavy(w, p, tr5_floor_data(w, s, best->x, best->z), 0);
            s->box &= 0x7fff;
        }
    }
}
/* 46c181. Only the marked sector under mesh 16 can break a static. */
void tr5_statue_break(Tr5Motion *w, Tr5Player *p, int room, int x, int y, int z) {
    if ((unsigned)room >= w->nr)
        return;
    Tr5Room *r = w->rooms + room;
    int sx = (x - r->x) >> 10, sz = (z - r->z) >> 10;
    if ((unsigned)sx >= r->nx || (unsigned)sz >= r->nz)
        return;
    Tr5Sector *sector = r->sectors + sx * r->nz + sz;
    if (!(sector->box & 0x8000))
        return;
    for (unsigned k = 0; k < w->nstatic; k++) {
        Tr5Static *s = w->statics + k;
        if (s->room != room || s->broken || s->object < 50 || s->object > 59 || (s->x >> 10) != (x >> 10) ||
            (s->z >> 10) != (z >> 10))
            continue;
        s->broken = 1;
        sector->box &= 0x7fff;
        tr5_impact(w->objects, x, y, z, 2);
        tr5_trigger_heavy(w, p, sector->data, 0);
    }
}
