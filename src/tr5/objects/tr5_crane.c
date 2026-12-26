#include "tr5_objects_internal.h"
#include <stdlib.h>

/* PCTomb5 43ef20. The load (142) owns the controller. The carriage
   (446) starts in a storage room and follows the ceiling over the load. */
void tr5_crane_init(Tr5Motion *w, Tr5Item *load) {
    Tr5Crane *c = &w->objects->crane;
    for (unsigned j = 0; j < w->objects->nitems; j++) {
        Tr5Item *i = w->objects->items + j;
        if (i->object != 446 || !i->collidable)
            continue;
        Tr5Player *p = &load->pose;
        Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
        if (!q.valid)
            return;
        c->load = load;
        c->carriage = i;
        p->y = q.ceiling + 1664;
        p->room = tr5_query(w, p->room, p->x, p->y, p->z).room;
        return;
    }
}

static int rail_clear(const Tr5Motion *w, const Tr5Player *p, int y, int dx, int dz) {
    Tr5Query q = tr5_query(w, p->room, p->x + dx, y, p->z + dz);
    return q.ceiling != TR5_NO_HEIGHT && q.ceiling <= y;
}

/* 441552. Choose a rail again at each tile centre. Preserve the
   short-circuit random draw even when both distances are different. */
static void traverse(Tr5Motion *w, Tr5Crane *c, int x, int z, int tracking) {
    Tr5Player *p = &c->load->pose;
    int y = c->carriage->pose.y;
    x = (x & ~1023) + 512;
    z = (z & ~1023) + 512;
    int dx = (int16_t)(x - p->x), dz = (int16_t)(z - p->z);
    if (!c->axis) {
        int across = rail_clear(w, p, y, 0, clamp(dz, -1, 1) * 1024);
        if (dx && rail_clear(w, p, y, clamp(dx, -1, 1) * 1024, 0) &&
            (abs(dx) > abs(dz) || !across || (tr5_random_control(w) & 1)))
            c->axis = 1;
        else if (dz && across)
            c->axis = 2;
    }
    int oldx = p->x, oldz = p->z;
    if (c->axis == 1)
        p->x += clamp(dx, -32, 32);
    if (c->axis == 2)
        p->z += clamp(dz, -32, 32);
    if (c->phase == -1 && (oldx != p->x || oldz != p->z))
        c->phase = 0;
    if ((p->x & 1023) == 512 && (p->z & 1023) == 512)
        c->axis = 0;
    if (tracking && x == p->x && z == p->z) {
        c->phase = 1;
        c->load->trigger = 30;
    }
}

/* 441410. Frame counter and controller age are distinct clocks. */
void tr5_crane_tick(Tr5Motion *w, const Tr5Player *lara) {
    Tr5Crane *c = &w->objects->crane;
    Tr5Item *load = c->load;
    if (!load || !load->active || load->hidden)
        return;
    Tr5Player *p = &load->pose, *rail = &c->carriage->pose;
    int x = lara->x, z = lara->z;
    int tracking = x >= 0xb000 && x <= 0xe000 && z >= 0x6800 && z <= 0xa800;
    if (c->age < 900) {
        if (!c->age || !(lara->ticks & 63)) {
            c->offset_x = tr5_random_control(w) % 7 - 3;
            c->offset_z = tr5_random_control(w) % 7 - 3;
        }
        x = 0xca00 + c->offset_x * 1024;
        z = 0x8600 + c->offset_z * 1024;
        tracking = 0;
        c->age++;
    } else if (!tracking) {
        x = 0xc800;
        z = 0x8400;
    }
    if (w->objects->played_clips & (UINT64_C(1) << 27)) {
        p->goal = 0;
        p->x = 0xba00;
        p->z = 0x8800;
        Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
        if (q.valid)
            p->y = q.ceiling + 1664;
    } else if (c->phase <= 0)
        traverse(w, c, x, z, tracking);
    else if (c->phase == 1) {
        if (load->trigger)
            load->trigger--;
        else if (!p->state)
            p->goal = 1;
        else if (p->frame == w->animations[p->animation].end) {
            c->phase = 2;
            p->fall = 6;
            p->y += 6;
        }
    } else if (c->phase == 2) {
        p->fall += 24;
        p->y += p->fall;
        Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
        if (q.valid && q.floor < p->y) {
            p->y = q.floor;
            if (p->fall > 48)
                p->fall = (-p->fall) >> 3;
            else {
                c->phase = 3;
                p->fall = 0;
            }
        } else if (q.valid && q.floor - p->y < 1536 && p->state)
            p->goal = 0;
    } else if (c->phase == 3) {
        p->fall -= 3;
        p->y += p->fall;
        if (p->y < rail->y + 1664) {
            p->y = rail->y + 1664;
            if (p->fall < -32) {
                c->axis = 1;
                p->fall = (-p->fall) >> 3;
            } else {
                c->axis = 0;
                c->phase = -1;
                p->fall = 0;
            }
        }
    }
    Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
    if (q.valid) {
        rail->x = p->x;
        rail->z = p->z;
        rail->y = q.ceiling;
        rail->room = tr5_query(w, p->room, p->x, rail->y, p->z).room;
        p->room = q.room;
    }
    tr5_item_animate(w, load);
}

/* 441d50. The centre test precedes the push. Glancing contact only
   damages Lara on the downward stroke. */
void tr5_crane_contact(Tr5Motion *w, Tr5Player *p) {
    Tr5Item *load = w->objects->crane.load;
    if (!load || load->hidden || p->health <= 0)
        return;
    Tr5Player *q = &load->pose;
    if (abs(p->x - q->x) > 2048 || abs(p->z - q->z) > 2048)
        return;
    Tr5Static bounds = {.x = q->x, .y = q->y, .z = q->z, .yaw = q->yaw};
    for (int k = 0; k < 6; k++)
        bounds.bounds[k] = tr5_best_bound(w, q, k);
    if (!tr5_static_overlap(w, p, &bounds, 100))
        return;
    int x = p->x & 1023, z = p->z & 1023;
    Tr5Player old = *p;
    if (!tr5_static_push(w, p, &old, &bounds, 100))
        return;
    if (x > 256 && x < 768 && z > 256 && z < 768)
        p->health = 0;
    else if (q->fall > 0)
        p->health -= 96;
    if (q->fall > 0) {
        /* 441e43 additionally draws a random XYZ position per droplet. */
        int count = 14 + (tr5_random_control(w) & 3);
        for (int j = 0; j < count; j++) {
            for (int k = 0; k < 3; k++)
                tr5_random_control(w);
            tr5_blood_rng(w, 1);
        }
    }
}
