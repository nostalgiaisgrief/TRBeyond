#include "tr5_creature.h"
#include "../player/tr5_combat.h"
#include "../objects/tr5_objects_internal.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
/* EnableBaddieAI 45b1a0. A full list replaces only a strictly more distant
 creature. The slot and target references reserve zero for null. */
static int32_t creature_distance(const Tr5Player *p, const int32_t camera[3]) {
    const int position[3] = {p->x, p->y, p->z};
    uint32_t sum = 0;
    for (int k = 0; k < 3; k++) {
        int32_t delta = (int32_t)((uint32_t)position[k] - (uint32_t)camera[k]) >> 8;
        sum += (uint32_t)delta * (uint32_t)delta;
    }
    return (int32_t)sum;
}

void tr5_creature_release(Tr5Objects *o, Tr5Item *i) {
    if (i->creature_active)
        o->slots[i->creature_active - 1] = 0;
    i->creature_active = 0;
}
int tr5_creature_enable(Tr5Objects *o, Tr5Item *i, int force) {
    if (i->creature_active)
        return 1;
    int slot = -1;
    int32_t farthest = force ? 0 : creature_distance(&i->pose, o->creature_camera);
    for (int k = 0; k < 5; k++) {
        if (!o->slots[k]) {
            slot = k;
            break;
        }
        int32_t d = creature_distance(&o->items[o->slots[k] - 1].pose, o->creature_camera);
        if (d > farthest) {
            slot = k;
            farthest = d;
        }
    }
    if (slot < 0)
        return 0;
    if (o->slots[slot]) {
        Tr5Item *old = &o->items[o->slots[slot] - 1];
        old->creature_active = 0;
        old->status = 3;
    }
    o->slots[slot] = (int)(i - o->items) + 1;
    i->creature_active = slot + 1;
    return 1;
}
static uint16_t word(const uint8_t *p) {
    uint16_t v;
    memcpy(&v, p, 2);
    return v;
}
static unsigned box_at(const Tr5Motion *w, const Tr5Player *p) {
    if ((unsigned)p->room >= w->nr)
        return 2047;
    const Tr5Room *r = &w->rooms[p->room];
    int x = (p->x - r->x) >> 10, z = (p->z - r->z) >> 10;
    if ((unsigned)x >= r->nx || (unsigned)z >= r->nz)
        return 2047;
    return (r->sectors[x * r->nz + z].box >> 4) & 2047;
}
static const uint8_t *ground_zones(const Tr5Objects *o, unsigned start, unsigned goal) {
    unsigned n = o->boxes.count;
    if (start >= n || goal >= n || n > 2048 || start == 2047 || goal == 2047)
        return 0;
    const uint8_t *zones = o->zones.data + 2 * n * (o->flipped[0] ? 6 : 1);
    return zones;
}

/* 40c070: a blocked route does not invalidate an authored target in this zone. */
int tr5_creature_same_zone(const Tr5Motion *w, const Tr5Player *p, const Tr5Player *target) {
    unsigned start = box_at(w, p), goal = box_at(w, target);
    const uint8_t *zones = ground_zones(w->objects, start, goal);
    return zones && word(zones + 2 * start) == word(zones + 2 * goal);
}
/* Ground zone 1, step 256/drop 512 (45b3d0). Search backwards from the
 destination in authored overlap order (408ba0). Only ordinary walking links. */
int tr5_creature_route(const Tr5Motion *w, const Tr5Player *p, const Tr5Player *enemy, int *x, int *z) {
    const Tr5Objects *o = w->objects;
    unsigned n = o->boxes.count, start = box_at(w, p), goal = box_at(w, enemy);
    const uint8_t *zones = ground_zones(o, start, goal);
    if (!zones || word(zones + 2 * start) != word(zones + 2 * goal))
        return 0;
    uint16_t zone = word(zones + 2 * start);
    *x = enemy->x;
    *z = enemy->z;
    if (start == goal)
        return 1;
    uint16_t queue[2048], next[2048];
    memset(next, 255, n * sizeof(*next));
    queue[0] = next[goal] = (uint16_t)goal;
    for (unsigned head = 0, tail = 1; head < tail && next[start] == 65535; head++) {
        unsigned id = queue[head];
        const uint8_t *box = o->boxes.data + 8 * id;
        for (unsigned j = word(box + 6) & 0x3fff; j < o->overlaps.count; j++) {
            unsigned edge = word(o->overlaps.data + 2 * j), b = edge & 2047;
            if (b < n && b != 2047 && next[b] == 65535 && word(zones + 2 * b) == zone) {
                const uint8_t *other = o->boxes.data + 8 * b;
                int dh = (int16_t)word(other + 4) - (int16_t)word(box + 4);
                if (dh <= 256 && dh >= -512 && !(word(other + 6) & 0x4000)) {
                    next[b] = (uint16_t)id;
                    queue[tail++] = (uint16_t)b;
                }
            }
            if (edge & 0x8000)
                break;
        }
    }
    if (next[start] == 65535)
        return 0;
    /* 4099a3: authored boxes can overlap. Once inside the next rectangle,
       advance the corridor even while the sector still names the old box. */
    while (start != goal) {
        const uint8_t *b = o->boxes.data + 8 * next[start];
        if (p->z < b[0] * 1024 || p->z >= b[1] * 1024 || p->x < b[2] * 1024 || p->x >= b[3] * 1024)
            break;
        start = next[start];
    }
    if (start == goal)
        return 1;
    /* 4099de: when successive boxes all contain the actor on the lateral
       axis, intersect their widths and steer down the open corridor. Stop at
       a bend instead of aiming across its inside corner. */
    for (int axis = 0; axis <= 2; axis += 2) {
        int side = axis ? 0 : 2;
        int lateral = axis ? p->z : p->x, forward = axis ? p->x : p->z;
        const uint8_t *first = o->boxes.data + 8 * start;
        int lo = first[side] * 1024, hi = first[side + 1] * 1024;
        int direction = 0;
        unsigned id = start;
        while (id != goal) {
            const uint8_t *box = o->boxes.data + 8 * next[id];
            int dir = forward < box[axis] * 1024 ? 1 : forward >= box[axis + 1] * 1024 ? -1 : 0;
            if (!dir || (direction && dir != direction) || lateral < box[side] * 1024 ||
                lateral >= box[side + 1] * 1024)
                break;
            direction = dir;
            if (lo < box[side] * 1024)
                lo = box[side] * 1024;
            if (hi > box[side + 1] * 1024)
                hi = box[side + 1] * 1024;
            id = next[id];
        }
        if (id == goal && id != next[start]) {
            int *cross = axis ? z : x;
            *cross = clamp(*cross, lo + 512, hi - 512);
            return 1;
        }
    }
    /* Keep a half-tile inset through the shared corridor. */
    const uint8_t *a = o->boxes.data + 8 * start, *b = o->boxes.data + 8 * next[start];
    for (int axis = 0; axis <= 2; axis += 2) {
        int lo = (a[axis] > b[axis] ? a[axis] : b[axis]),
            hi = (a[axis + 1] < b[axis + 1] ? a[axis + 1] : b[axis + 1]);
        int *out = axis ? x : z;
        if (lo < hi)
            *out = clamp(*out, lo * 1024 + 512, hi * 1024 - 512);
        else
            *out = b[axis] >= a[axis + 1] ? b[axis] * 1024 + 512 : b[axis + 1] * 1024 - 512;
    }
    return 1;
}
void tr5_creature_animation(const Tr5Motion *w, Tr5Item *i, int offset, int state) {
    int anim = w->objects->object_animations[i->object] + offset;
    if ((unsigned)anim >= w->na)
        return;
    i->pose.animation = (int16_t)anim;
    i->pose.frame = w->animations[anim].base;
    i->pose.state = (int16_t)state;
}
/* Ground turn and tilt, 40b06c and 40b1b0. */
int tr5_creature_turn(const Tr5Motion *w, Tr5Player *p, int x, int z, int limit) {
    if (!limit)
        return 0;
    int dx = x - p->x, dz = z - p->z;
    int angle = (int16_t)(tr5_angle(w, dz, dx) - p->yaw);
    int radius = p->speed * 16384 / limit;
    if (abs(angle) > 16384 &&
        (int32_t)((uint32_t)dx * dx + (uint32_t)dz * dz) < (int32_t)((uint32_t)radius * radius))
        limit >>= 1;
    angle = clamp(angle, -limit, limit);
    p->yaw = (int16_t)(p->yaw + angle);
    return angle;
}
void tr5_creature_move(Tr5Motion *w, Tr5Item *i, int lean) {
    Tr5Player *p = &i->pose;
    int tilt = clamp((int16_t)(lean * 4 - p->roll), -546, 546);
    if (abs(p->roll) < 2730 || abs(p->roll) > 5460)
        tilt >>= 1;
    p->roll = (int16_t)(p->roll + tilt);
    int x = p->x, z = p->z;
    tr5_item_animate(w, i);
    if (i->required == p->state)
        i->required = 0;
    Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
    if (!q.valid || q.floor < p->y - 256 || q.floor > p->y + 512 || q.floor - q.ceiling < 512) {
        p->x = x;
        p->z = z;
    } else {
        p->room = (int16_t)q.room;
        p->y = q.floor > p->y + 64 ? p->y + 64 : q.floor;
    }
    if (i->status == 2) {
        tr5_creature_release(w->objects, i);
        i->active = i->collidable = 0;
    }
}

/* PC guard 46f8c8. CreatureDeath (40a090) releases carried items only after
   the final animation command. DropCarriedItems (40c5a0) centres them on the tile. */
void tr5_guard_death(Tr5Motion *w, Tr5Item *guard, const Tr5Player *lara) {
    Tr5Player *p = &guard->pose;
    if (p->state != 6 && p->state != 8) {
        guard->max_turn = 0;
        int angle = tr5_enemy_info(w, guard, lara).angle;
        int front = abs(angle) < 0x3000;
        tr5_creature_animation(w, guard, front ? 11 : 16, front ? 6 : 8);
        p->yaw = (int16_t)(p->yaw + angle - (front ? 0 : 32768));
    }
    tr5_creature_move(w, guard, 0);
    if (guard->status != 2)
        return;
    p->health = -16384;
    int owner = (int)(guard - w->objects->items);
    for (unsigned j = 0; j < w->objects->nitems; j++) {
        if (w->objects->pickup_owner[j] != owner)
            continue;
        Tr5Item *item = &w->objects->items[j];
        Tr5Player *q = &item->pose;
        q->x = (p->x & ~1023) + 512;
        q->z = (p->z & ~1023) + 512;
        q->room = p->room;
        Tr5Query floor = tr5_query(w, q->room, q->x, p->y, q->z);
        q->y = (floor.valid ? floor.floor : p->y) - tr5_frame_bound(w, q, 3);
        item->flags |= 0x20;
        w->objects->pickup_owner[j] = -1;
    }
}

int tr5_creature_sight(const Tr5Motion *w, const Tr5Player *p, const Tr5Player *lara, int height) {
    int top = tr5_best_bound(w, lara, 2), bottom = tr5_best_bound(w, lara, 3);
    Tr5Point from = {p->x, p->y - height, p->z, p->room};
    Tr5Point end = {lara->x, lara->y + ((3 * top + bottom) >> 2), lara->z, lara->room};
    return tr5_weapon_los(w, from, &end, NULL);
}

/* PC CreatureJoint 40b240. */
void tr5_creature_aim(Tr5Item *i, int a, int b, int c, int d) {
    int goal[] = {a, b, c, d};
    for (int j = 0; j < 4; j++) {
        int step = clamp((int16_t)(goal[j] - i->aim[j]), -546, 546);
        i->aim[j] = (int16_t)clamp(i->aim[j] + step, -12288, 12288);
    }
}
/* CreatureAIInfo 4086c0 and violent GetCreatureMood 409151. */
Tr5EnemyInfo tr5_enemy_info(const Tr5Motion *w, Tr5Item *i, const Tr5Player *target) {
    Tr5Player *p = &i->pose;
    int pivot = i->object == TR5_SUBMARINE ? 200 : 50;
    int dx = target->x - p->x + mul_shift(tr5_sin(w, target->move_angle), target->speed * 14, 14) -
             mul_shift(tr5_sin(w, p->yaw), pivot, 14);
    int dz = target->z - p->z + mul_shift(tr5_cos(w, target->move_angle), target->speed * 14, 14) -
             mul_shift(tr5_cos(w, p->yaw), pivot, 14);
    Tr5EnemyInfo a = {.distance = INT_MAX};
    if (abs(dx) <= 32000 && abs(dz) <= 32000)
        a.distance = dx * dx + dz * dz;
    int bearing = tr5_angle(w, dz, dx);
    a.angle = (int16_t)(bearing - p->yaw);
    a.enemy_facing = (int16_t)(bearing - target->yaw - 32768);
    int vertical = p->y - target->y;
    if (target->state == 71 || target->state == 72 || (target->state >= 80 && target->state <= 87))
        vertical -= 384;
    int horizontal = abs(dx) > abs(dz) ? abs(dx) + (abs(dz) >> 1) : abs(dz) + (abs(dx) >> 1);
    a.pitch = (int16_t)tr5_angle(w, horizontal, vertical);
    a.ahead = abs(a.angle) < 16384;
    a.bite = a.ahead && target->health > 0 && abs(target->y - p->y) <= 512;
    int x, z;
    if (i->object == TR5_SUBMARINE) {
        a.turn = tr5_creature_turn(w, p, target->x, target->z, i->max_turn);
        return a;
    }
    a.reachable = target->health > 0 && tr5_creature_route(w, p, target, &x, &z);
    if (target->health <= 0)
        i->mood = 0;
    else if (a.reachable || tr5_creature_same_zone(w, p, target))
        i->mood = 1;
    else if (i->mood == 1)
        i->mood = 0;
    else if (i->hit_status)
        i->mood = 2;
    /* PC 43b894 halves the previous turn limit before CreatureTurn. */
    if (i->object == TR5_HOUND && !i->mood)
        i->max_turn >>= 1;
    if (a.reachable)
        a.turn = tr5_creature_turn(w, p, x, z, i->max_turn);
    return a;
}
