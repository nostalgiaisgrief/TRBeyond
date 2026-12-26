#include "tr5_creature.h"
#include "../objects/tr5_objects_internal.h"
#include "../player/tr5_combat.h"
#include <stdlib.h>

enum { TORPEDO = 144, DECOY = 145 };

static int limit(int value, int max) {
    return value > max ? max : value < -max ? -max : value;
}

static void sound(Tr5Player *p, int id) {
    if (p->nsounds < 16)
        p->sounds[p->nsounds++] = id;
}

static Tr5Missile *allocate(Tr5Objects *o, int type, const Tr5Player *from) {
    for (int n = 0; n < TR5_MAX_MISSILES; n++) {
        Tr5Missile *m = &o->missiles[n];
        if (!m->active) {
            *m = (Tr5Missile){.active = 1, .type = type, .target = -1, .room = from->room, .yaw = from->yaw};
            return m;
        }
    }
    return NULL;
}

/* PCTomb5 45c830. The final exhaust sample on joint four is also the launch point. */
static void launch(Tr5Motion *w, Tr5Item *i, Tr5Player *p) {
    Tr5Missile *m = allocate(w->objects, TORPEDO, &i->pose);
    if (!m)
        return;
    int x = 0, pos[3];
    for (int j = 0; j < 8; j++) {
        x = (tr5_random_control(w) & 127) - 414;
        for (int k = 0; k < 3; k++)
            tr5_random_control(w);
    }
    if (!tr5_actor_point(w, i, 4, x, -320, 352, pos)) {
        m->active = 0;
        return;
    }
    m->x = pos[0];
    m->y = pos[1];
    m->z = pos[2];
    Tr5Query q = tr5_query(w, m->room, m->x, m->y, m->z);
    if (q.valid)
        m->room = q.room;
    sound(p, 398);
}

/* 45d3f0. Use the authored animation's forward speed, without ground snapping. */
void tr5_submarine_tick(Tr5Motion *w, Tr5Item *i, Tr5Player *lara) {
    if (!i->active || (i->flags & 0x8000) || !tr5_creature_enable(w->objects, i, 0))
        return;
    i->status = 1;
    Tr5Player *p = &i->pose;
    Tr5EnemyInfo a = tr5_enemy_info(w, i, lara);
    int turn = a.turn;
    int lean = limit(i->turns + (turn >> 1), 2048);
    i->turns = lean - limit(lean, 64);
    int tilt = limit(lean * 4 - p->roll, 546);
    if (abs(p->roll) < 2730 || abs(p->roll) > 5460)
        tilt >>= 1;
    p->roll += tilt;
    i->max_turn = 364;
    if (i->fired < i->trigger)
        i->fired++;
    p->goal = 1;
    if (tr5_enemy_targetable(w, i, lara, a)) {
        if (i->fired >= i->trigger && a.ahead) {
            launch(w, i, lara);
            i->fired = 0;
        }
        if (a.distance < 3072 * 3072)
            p->goal = 0;
        else
            sound(lara, 385);
        if (a.distance < 1024 * 1024) {
            i->max_turn = 0;
            p->yaw += limit(a.angle, 364);
        }
    }
    int aim = a.pitch - 8192;
    tr5_creature_aim(i, aim, aim, 0, 0);
    int x = p->x, z = p->z;
    tr5_item_animate(w, i);
    Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
    /* Flying LOT 45b4d2 and CreatureAnimation 40a8b5. */
    int dy = limit(lara->y - p->y, 16);
    int bounds[6] = {0};
    tr5_frame_bounds(w, p, bounds);
    if (!q.valid || !(w->rooms[q.room].flags & 1) || p->y > q.floor ||
        p->y + bounds[2] < q.ceiling) {
        p->x = x;
        p->z = z;
        q = tr5_query(w, p->room, x, p->y, z);
        if (!q.valid)
            return;
    }
    p->room = q.room;
    if (p->y + dy > q.floor) {
        p->y = q.floor;
        dy = 0;
    } else if (p->y + bounds[2] + dy < q.ceiling)
        dy = 0;
    p->y += dy;
    int pitch = p->speed ? limit((int16_t)tr5_angle(w, p->speed, -dy), 3640) : 0;
    p->pitch += limit(pitch - p->pitch, 182);
    /* 40b400 called with -14080 sets an absolute depth limit. */
    if (p->y < 14080) {
        p->y = q.floor < 14080 ? q.floor : 14080;
        if (p->pitch > 0)
            p->pitch -= limit(p->pitch, 364);
    }
}

/* 45c9f0. The wrap branch for pitch really does subtract the requested yaw. */
void tr5_torpedo_step(const Tr5Motion *w, Tr5Missile *m, int x, int y, int z) {
    int16_t yaw, pitch;
    tr5_vector_angles(w, x - m->x, y - m->y, z - m->z, &yaw, &pitch);
    if (m->speed < 48)
        m->speed += 4;
    else if (m->speed < 192)
        m->speed++;
    if (m->age++ < 60) {
        int h = (uint16_t)yaw - (uint16_t)m->yaw;
        int v = (uint16_t)pitch - (uint16_t)m->pitch;
        if (abs(h) > 32768)
            h = -h;
        if (abs(v) > 32768)
            v = (uint16_t)m->pitch - (uint16_t)yaw;
        m->yaw += limit(h >> 3, 512);
        m->pitch += limit(v >> 3, 512);
    }
    m->roll += m->speed * 16;
    int speed = (tr5_cos(w, m->pitch) * m->speed) >> 14;
    m->x += (tr5_sin(w, m->yaw) * speed) >> 14;
    m->y += (tr5_sin(w, -m->pitch) * m->speed) >> 14;
    m->z += (tr5_cos(w, m->yaw) * speed) >> 14;
}

static void torpedo(Tr5Motion *w, Tr5Missile *m, Tr5Player *p) {
    Tr5Objects *o = w->objects;
    int target[] = {p->x, p->y, p->z};
    int acquiring = m->target < 0;
    if (acquiring) {
        for (int n = 0; n < TR5_MAX_MISSILES; n++)
            if (o->missiles[n].active && o->missiles[n].type == DECOY) {
                m->target = n;
                break;
            }
    }
    if (m->target >= 0) {
        const Tr5Missile *d = &o->missiles[m->target];
        if (d->active && d->type == DECOY) {
            target[0] = d->x;
            target[1] = d->y;
            target[2] = d->z;
            if (!acquiring)
                for (int k = 0; k < 3; k++)
                    m->last[k] = target[k] >> 2;
        } else {
            for (int k = 0; k < 3; k++)
                target[k] = m->last[k] * 4;
        }
    }
    sound(p, 244);
    int x = m->x, y = m->y, z = m->z;
    tr5_torpedo_step(w, m, target[0], target[1], target[2]);
    Tr5Query q = tr5_query(w, m->room, m->x, m->y, m->z);
    if (!q.valid || m->y >= q.floor || m->y <= q.ceiling || !(w->rooms[q.room].flags & 1)) {
        tr5_impact(o, x, y, z, 1);
    } else if (tr5_missile_near(w, p, m, 200)) {
        tr5_impact(o, m->x, m->y, m->z, 1);
        sound(p, 401);
        p->health -= 200;
        p->suit.stress += p->suit.stress < 127 ? 128 : -1;
    } else {
        m->room = q.room;
        if (p->suit.stress < 224 && tr5_missile_near(w, p, m, 400))
            p->suit.stress += 32;
        return;
    }
    sound(p, 397);
    m->active = 0;
}

/* 47c6d0. A failed allocation leaves both stock and cooldown unchanged. */
int tr5_release_decoy(Tr5Motion *w, Tr5Player *p) {
    Tr5Objects *o = w->objects;
    if (!o->inventory[172])
        return 0;
    Tr5Missile *m = allocate(o, DECOY, p);
    if (!m)
        return 0;
    int xyz[3] = {0, -112, -112};
    Tr5JointCache cache;
    if (!tr5_lara_joint_cache(w, p, &cache) || !tr5_cached_joint(&cache, p, 7, xyz)) {
        m->active = 0;
        return 0;
    }
    Tr5Query q = tr5_query(w, p->room, xyz[0], xyz[1], xyz[2]);
    int blocked = !q.valid || q.floor < xyz[1];
    m->x = blocked ? p->x : xyz[0];
    m->y = xyz[1];
    m->z = blocked ? p->z : xyz[2];
    m->room = blocked ? p->room : q.room;
    m->yaw += 32768;
    m->speed = 32;
    m->fall = -128;
    o->inventory[172]--;
    o->decoy_delay = 150;
    sound(p, 403);
    return 1;
}

/* 45cfb0. Lifetime after settling is independent of the initial 300 ticks. */
static void decoy(const Tr5Motion *w, Tr5Missile *m) {
    if (m->fall) {
        m->pitch += 546;
        m->roll += 910;
    }
    int x = m->x + ((m->speed * tr5_sin(w, m->yaw)) >> 14);
    int z = m->z + ((m->speed * tr5_cos(w, m->yaw)) >> 14);
    if (w->rooms[m->room].flags & 1) {
        m->fall += (5 - m->fall) >> 1;
        m->speed += (5 - m->speed) >> 1;
    } else
        m->fall += 6;
    int y = m->y + m->fall;
    Tr5Query q = tr5_query(w, m->room, x, y, z);
    if (!q.valid || q.floor <= q.ceiling) {
        m->speed = m->fall = 0;
    } else {
        m->room = q.room;
        m->x = x;
        m->z = z;
        if (y >= q.floor) {
            y = q.floor;
            m->speed = m->fall = 0;
        } else if (y <= q.ceiling) {
            y = q.ceiling;
            m->fall = -m->fall / 2;
        }
        m->y = y;
    }
    if (m->age < 300)
        m->age++;
    else if (!m->speed && !m->fall && m->rest++ > 90)
        m->active = 0;
}

void tr5_dive_tick(Tr5Motion *w, Tr5Player *p, unsigned input) {
    Tr5Objects *o = w->objects;
    for (int j = 0; j < TR5_MAX_MISSILES; j++) {
        Tr5Missile *m = &o->missiles[j];
        if (!m->active)
            continue;
        if (m->type == TORPEDO)
            torpedo(w, m, p);
        else if (m->type == DECOY)
            decoy(w, m);
    }
    if (o->decoy_delay)
        o->decoy_delay--;
    int pressed = !!(input & TR5_SPRINT);
    if (pressed && !o->decoy_pressed && !o->decoy_delay && p->water_status == 1 && p->health > 0)
        tr5_release_decoy(w, p);
    o->decoy_pressed = pressed;
}
