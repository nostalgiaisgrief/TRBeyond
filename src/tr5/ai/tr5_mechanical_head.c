#include "tr5_mechanical_head.h"
#include "../objects/tr5_objects_internal.h"
#include "../player/tr5_combat.h"
#include <stdlib.h>
#include <math.h>

/* PCTomb5 436fe0. The eight pieces are indexed by yaw, not item order. */
void tr5_head_init(Tr5Objects *o, Tr5Item *i) {
    Tr5MechanicalHead *h = &o->head;
    h->base = h->reward = -1;
    for (int k = 0; k < 8; k++)
        h->pieces[k] = -1;
    for (unsigned j = 0; j < o->nitems; j++) {
        Tr5Item *part = o->items + j;
        if (part->object == 438 && h->base < 0)
            h->base = j;
        if (part->object == 175 && h->reward < 0)
            h->reward = j;
        if (part->object == 439 && !(part->pose.yaw & 8191))
            h->pieces[(uint16_t)part->pose.yaw >> 13] = j;
    }
    if (h->base < 0 || h->reward < 0)
        return;
    for (int k = 0; k < 8; k++)
        if (h->pieces[k] < 0)
            return;
    h->owner = i;
    i->pose.y -= 640;
    h->height = i->pose.y - 640;
    h->timer = 90;
    i->pose.state = 0;
    o->items[h->reward].hidden = 1;
    o->items[h->reward].status = 3;
}

static int visible(const Tr5Motion *w, const int a[3], int room, const int b[3]) {
    Tr5Point to = {b[0], b[1], b[2], room};
    return tr5_weapon_los(w, (Tr5Point){a[0], a[1], a[2], room}, &to, NULL);
}
static int turn(int16_t *angle, int goal, int shift) {
    int delta = (goal & 65535) - (uint16_t)*angle;
    if (delta > 32768)
        delta -= 65536;
    if (delta < -32768)
        delta += 65536;
    *angle += (delta >> shift);
    return delta;
}
/* 437843. Track the hips once the head can see Lara's head. */
static void aim(Tr5Motion *w, Tr5MechanicalHead *h, Tr5Player *lara, int origin[3], int head[3]) {
    Tr5Player *p = &h->owner->pose;
    int64_t distance = 0;
    for (int n = 0; n < 3; n++) {
        int64_t d = head[n] - origin[n];
        distance += d * d;
    }
    h->tracking = distance < ((int64_t)8193 * 8193) && lara->health > 0 && !w->objects->burning &&
                  (h->target[0] || h->target[1] || h->target[2]) && visible(w, origin, p->room, head);
    if (h->tracking) {
        for (int n = 0; n < 3; n++)
            h->target[n] = 0;
        tr5_cached_joint(&w->objects->lara_joints, lara, 0, h->target);
        h->shift = 3;
    } else {
        int reverse = !(tr5_random_control(w) & 127) && h->age > 150;
        if (h->timer-- <= 0 || reverse) {
            int elevation = 4096 - (tr5_random_control(w) >> 2);
            int yaw = tr5_random_control(w);
            yaw = reverse ? (yaw & 16383) + p->yaw + 24576 : yaw * 2;
            int range = 8192 + (tr5_random_control(w) & 8191);
            int r = tr5_cos(w, elevation) * range >> 14;
            h->target[0] = origin[0] + (tr5_sin(w, yaw) * r >> 14);
            h->target[1] = origin[1] + (tr5_sin(w, elevation) * range >> 14);
            h->target[2] = origin[2] + (tr5_cos(w, yaw) * r >> 14);
            if (reverse)
                h->age = 0;
            h->shift = reverse ? 2 : 3 + (tr5_random_control(w) & 2);
            h->timer = (8 + (tr5_random_control(w) & 3)) * h->shift;
        }
    }
}
static void point_at(Tr5Motion *w, Tr5MechanicalHead *h, int origin[3], int fall) {
    int16_t yaw, pitch;
    tr5_vector_angles(w, h->target[0] - origin[0], h->target[1] - origin[1], h->target[2] - origin[2], &yaw,
                      &pitch);
    Tr5Player *p = &h->owner->pose;
    h->beam_pitch = pitch;
    int dy = turn(&p->yaw, yaw, h->shift);
    int dx = turn(&p->pitch, pitch + 3328, h->shift);
    if (h->phase != 1)
        return;
    if (h->tracking) {
        if (!(!(tr5_random_control(w) & 31) && abs(dx) < 1024 && abs(dy) < 1024 && !fall) &&
            (tr5_random_control(w) & 511))
            return;
    } else {
        if ((tr5_random_control(w) & 63) || h->age <= 300)
            return;
        h->age = 0;
    }
    h->phase = 2;
    h->timer = 0;
}

/* Eye beams are clipped once at discharge. Sample the clipped segment against
   Lara's animated bounds as she moves through it (438140..438373). */
static void beam(Tr5Motion *w, Tr5MechanicalHead *h, Tr5Player *lara, int k) {
    Tr5Player *p = &h->owner->pose;
    int *a = h->eye[k], *b = h->end[k];
    if (!(h->owner->mesh_bits & (2u << k)))
        return;
    if (!tr5_actor_point(w, h->owner, k + 1, 0, 0, 0, a))
        return;
    if (h->timer < 90)
        return;
    int angle = -h->beam_pitch;
    int r = tr5_cos(w, angle) >> 1;
    Tr5Point end = {a[0] + (tr5_sin(w, p->yaw) * r >> 14), a[1] + (tr5_sin(w, angle) >> 1),
                    a[2] + (tr5_cos(w, p->yaw) * r >> 14), p->room};
    if (h->timer == 90) {
        tr5_weapon_los(w, (Tr5Point){a[0], a[1], a[2], p->room}, &end, NULL);
        b[0] = end.x;
        b[1] = end.y;
        b[2] = end.z;
    }
    int ray[3] = {end.x, end.y, end.z};
    int lo[3] = {2147483647, lara->y + tr5_frame_bound(w, lara, 2), 2147483647};
    int hi[3] = {-2147483647, lara->y + tr5_frame_bound(w, lara, 3), -2147483647};
    for (int t = 0; t < 4; t++) {
        int x = tr5_frame_bound(w, lara, t & 1), z = tr5_frame_bound(w, lara, 4 + (t >> 1));
        int sn = tr5_sin(w, lara->yaw), cs = tr5_cos(w, lara->yaw);
        int v[3] = {lara->x + ((x * cs + z * sn) >> 14), 0, lara->z + ((z * cs - x * sn) >> 14)};
        for (int j = 0; j < 3; j += 2) {
            if (v[j] < lo[j])
                lo[j] = v[j];
            if (v[j] > hi[j])
                hi[j] = v[j];
        }
    }
    int center[3] = {lara->x, lara->y, lara->z};
    double distance = 0;
    for (int j = 0; j < 3; j++) {
        center[j] += (tr5_frame_bound(w, lara, 2 * j) + tr5_frame_bound(w, lara, 2 * j + 1)) >> 1;
        double d = center[j] - a[j];
        distance += d * d;
    }
    int range = (int)sqrt(distance);
    if (range >= 8192)
        return;
    int step[3], stop = 0;
    for (int j = 0; j < 3; j++) {
        int delta = ray[j] - a[j];
        if (range + 512 < 8192)
            delta = delta * (range + 512) / 8192;
        step[j] = delta >> 5;
    }
    for (int n = 0; n < 32; n++) {
        if (stop && !--stop)
            break;
        int j = 0, near_end = 1;
        for (; j < 3; j++)
            if (abs(b[j] - a[j] - n * step[j]) >= 280)
                near_end = 0;
        if (near_end)
            stop = 2;
        for (j = 0; j < 3; j++) {
            int v = a[j] + step[j] * n;
            if (v <= lo[j] || v >= hi[j])
                break;
        }
        if (j == 3) {
            lara->health = 0;
            w->objects->burning = 1;
            return;
        }
    }
}
static void collapse(Tr5Motion *w, Tr5MechanicalHead *h, Tr5Player *lara) {
    Tr5Objects *o = w->objects;
    Tr5Player *p = &h->owner->pose;
    if (!(lara->ticks & 7) && p->state < 8)
        o->items[h->pieces[p->state++]].pose.goal = 2;
    for (int n = 0; n < 8; n++) {
        Tr5Item *s = o->items + h->pieces[n];
        if (!s->hidden && s->pose.animation == o->object_animations[439] + 1 &&
            s->pose.frame == w->animations[s->pose.animation].end) {
            s->hidden = 1;
            s->active = 0;
            tr5_impact(o, p->x, p->y, p->z, 2);
        }
    }
    p->y = h->height - ((tr5_sin(w, h->angle) * (192 - p->speed)) >> 14);
    h->angle += 182 * p->speed;
    if (!(lara->ticks & 7)) {
        h->timer = p->yaw + (tr5_random_control(w) & 16383) - 4096;
        h->age = (tr5_random_control(w) & 4096) - 2048;
    }
    turn(&p->yaw, h->timer, 2);
    turn(&p->pitch, h->age, 2);
    if (++p->speed <= 136)
        return;
    o->items[h->base].hidden = 1;
    o->items[h->base].active = 0;
    h->owner->active = 0;
    h->owner->hidden = 1;
    p->y -= 256;
    tr5_impact(o, p->x, p->y, p->z, 1);
    tr5_wave(o, p->x, p->y, p->z, 32, 160, 64, 36, 0, 0x008040);
    o->items[h->reward].pose.y = p->y;
    Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
    if (q.valid)
        /* 43865b -> 47d9d0 queries the floor beneath the explosion.
           At the top of the bob the explosion can be in the room above. */
        tr5_trigger_heavy(w, lara, tr5_floor_data(w, &w->rooms[q.room].sectors[q.sector], p->x, p->z), 0);
}

/* 437680..438782 */
void tr5_head_tick(Tr5Motion *w, Tr5Item *i, Tr5Player *lara) {
    Tr5Objects *o = w->objects;
    Tr5MechanicalHead *h = &o->head;
    if (h->owner != i || !i->active || i->hidden)
        return;
    Tr5Player *p = &i->pose;
    if (h->phase == 3) {
        collapse(w, h, lara);
        return;
    }
    int origin[3], head[3] = {0};
    if (!tr5_actor_point(w, i, 0, 0, 168, 248, origin))
        return;
    tr5_cached_joint(&o->lara_joints, lara, 14, head);
    if (!h->phase) {
        if (h->angle < 8) {
            if (!(lara->ticks & 7)) {
                Tr5Item *s = o->items + h->pieces[h->angle++];
                s->active = s->status = 1;
                s->flags |= 0x3e00;
            }
        } else if (p->y > h->height) {
            p->fall += 3;
            if (p->fall > 32)
                p->fall = 32;
            p->y -= p->fall;
        } else if (visible(w, origin, p->room, head)) {
            h->phase = 1;
            h->height = p->y;
            h->angle = 2640;
        }
    } else {
        h->age++;
        p->y = h->height - (tr5_sin(w, h->angle) * 128 >> 14);
        h->angle += 546;
        tr5_actor_point(w, i, 0, 0, 168, 248, origin);
        if (h->phase == 1) {
            aim(w, h, lara, origin, head);

            point_at(w, h, origin, lara->fall);
        } else {
            h->shift = 3;
            point_at(w, h, origin, lara->fall);
            if (h->timer <= 90)
                h->timer++;
            if (h->timer == 90)
                h->life = 100;
            if (lara->health <= 0 || o->burning || (h->timer > 90 && (h->life -= 2) <= 0)) {
                h->phase = 1;
                h->age = 0;
            } else
                for (int k = 0; k < 2; k++)
                    beam(w, h, lara, k);
        }
    }
    if (i->mesh_bits & 6)
        return;
    for (int k = 0; k < 8; k++) {
        Tr5Player *s = &o->items[h->pieces[k]].pose;
        if (s->animation == o->object_animations[439] && s->frame != w->animations[s->animation].end)
            return;
    }
    h->phase = 3;
    p->speed = 3;
    h->timer = p->yaw + (tr5_random_control(w) & 4096) - 2048;
    h->age = p->pitch + (tr5_random_control(w) & 4096) - 2048;
}
