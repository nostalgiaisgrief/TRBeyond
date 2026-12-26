#include "tr5_creature.h"
#include "../objects/tr5_objects_internal.h"
#include "../player/tr5_combat.h"
#include <stdlib.h>
#include <string.h>

enum { SENTRY = 1, ALERT = 1, LEFT = 2, RIGHT = 4 };

/* PC 43f420 and 4773bc. The Base uses standing and seated guards,
   with a separate AI_GUARD marker for sentries. */
void tr5_guard_start(const Tr5Motion *w, Tr5Item *i) {
    Tr5Player *p = &i->pose;
    if (i->object == TR5_SNIPER) {
        /* PC 478180 uses the original 12-bit sine table with a 14-bit shift. */
        p->y += 512;
        p->x += mul_shift(tr5_sin(w, p->yaw + 16384), 256, 14);
        p->z += mul_shift(tr5_cos(w, p->yaw + 16384), 256, 14);
        p->state = p->goal = 1;
        return;
    }
    if (i->object == TR5_ARMED_CREW) {
        p->state = p->goal = 1;
        i->swap_mesh = 0x2400;
    }
    if (i->trigger == 3) {
        tr5_creature_animation(w, i, 28, 15);
        p->goal = 15;
    }
    Tr5Span markers = w->objects->ai_markers;
    for (unsigned j = 0; j < markers.count; j++) {
        const uint8_t *m = markers.data + j * 24;
        int16_t type, room;
        int32_t x, z;
        memcpy(&type, m, 2);
        memcpy(&room, m + 2, 2);
        memcpy(&x, m + 4, 4);
        memcpy(&z, m + 12, 4);
        if (type == 378 && room == p->room && llabs((long long)x - p->x) < 512 &&
            llabs((long long)z - p->z) < 512)
            i->ai_mode = SENTRY;
    }
}

/* 40bbe0. The idle glance persists until another roll changes it. */
static int glance(Tr5Motion *w, Tr5Item *i) {
    int r = tr5_random_control(w);
    if (r < 512)
        i->guard_flags = (i->guard_flags & ALERT) | (r < 256 ? LEFT | RIGHT : r < 384 ? LEFT : RIGHT);
    int side = i->guard_flags & (LEFT | RIGHT);
    return side == LEFT ? -16384 : side == RIGHT ? 16384 : 0;
}

/* 46fa4e and 40ba70 alert only active creatures of the same kind. */
static void alert_guards(Tr5Motion *w, Tr5Item *i, const Tr5Player *lara, Tr5EnemyInfo a) {
    if (i->object != TR5_ARMED_CREW && abs(i->pose.y - lara->y) >= 1280)
        return;
    if (!i->hit_status && !(a.distance < 0x400000 && lara->speed > 20) &&
        !(lara->health > 0 && a.distance < 0x4000000 && abs((int16_t)(a.angle - i->aim[2])) < 8192 &&
          tr5_creature_sight(w, &i->pose, lara, 768)))
        return;
    for (int k = 0; k < 5; k++) {
        int j = w->objects->slots[k] - 1;
        if (j < 0)
            continue;
        Tr5Item *other = w->objects->items + j;
        if (other->object == i->object && other->status == 1)
            other->guard_flags |= ALERT;
    }
}

/* 46f66d samples the floor at successive 870-unit offsets before turning. */
static int gap(const Tr5Motion *w, const Tr5Player *p, const Tr5Player *lara) {
    int dx = mul_shift(tr5_sin(w, p->yaw), 870, 14), dz = mul_shift(tr5_cos(w, p->yaw), 870, 14);
    Tr5Query here = tr5_query(w, p->room, p->x, p->y, p->z),
             there = tr5_query(w, lara->room, lara->x, lara->y, lara->z);
    if (!here.valid || !there.valid || here.sector < 0 || there.sector < 0 ||
        ((w->rooms[here.room].sectors[here.sector].box >> 4) & 2047) ==
            ((w->rooms[there.room].sectors[there.sector].box >> 4) & 2047))
        return 0;
    for (int k = 1; k <= 3; k++) {
        Tr5Query q = tr5_query(w, p->room, p->x + k * dx, p->y, p->z + k * dz);
        if (!q.valid)
            return 0;
        if (k > 1 && abs(q.floor - p->y) < 256)
            return k == 2 ? 27 : 28;
        if (q.floor - p->y <= 384)
            return 0;
    }
    return 0;
}

/* 46fb55 dispatch for object 37. Firing is latched until the next aim. */
int tr5_guard_decide(Tr5Motion *w, Tr5Item *i, Tr5EnemyInfo a, int fire, int same_zone, int blocked,
                     int jump) {
    Tr5Player *p = &i->pose;
    int head = 0, yaw = 0, pitch = 0, shot = 0;
    int attack = fire && (a.distance < 0x1000000 || !same_zone);
    int last = p->frame == w->animations[p->animation].end;
    i->max_turn = 0;
    switch (p->state) {
    case 1:
        i->attack = 0;
        head = a.angle;
        if (a.ahead && !i->ai_mode) {
            yaw = a.angle >> 1;
            pitch = a.pitch;
        }
        if (i->required)
            p->goal = i->required;
        else if (i->ai_mode == SENTRY)
            head = glance(w, i);
        else if (abs(a.angle) > 20480)
            p->goal = 2;
        else if (fire)
            p->goal = attack ? 4 : 5;
        else if (jump) {
            tr5_creature_animation(w, i, 41, 26);
            p->goal = jump;
        } else if (blocked)
            p->goal = 31;
        else
            p->goal = !i->mood ? 1 : a.distance < 0x900000 ? 5 : 7;
        break;
    case 2:
        i->attack = 0;
        p->yaw = (int16_t)(p->yaw + (a.angle < 0 ? 364 : -364) + (last ? 32768 : 0));
        break;
    case 4:
    case 3:
        yaw = head = a.angle >> 1;
        if (a.ahead)
            pitch = a.pitch;
        p->yaw = (int16_t)(p->yaw + clamp(a.angle, -364, 364));
        if (p->state == 4) {
            i->attack = 0;
            p->goal = fire ? 3 : 1;
        } else if (!i->attack) {
            i->attack = 1;
            i->fired = 2;
            shot = 1;
        }
        break;
    case 5:
    case 7:
        i->max_turn = p->state == 5 ? 910 : 1820;
        if (attack)
            p->goal = 4;
        else if (jump) {
            i->max_turn = 0;
            tr5_creature_animation(w, i, 41, 26);
            p->goal = jump;
        } else if (p->state == 5) {
            if (a.distance < 0x100000 || (blocked && !i->ai_mode))
                p->goal = 1;
            else if (a.distance > 0x900000)
                p->goal = 7;
        } else if (blocked)
            p->goal = 1;
        else if (a.distance < 0x900000)
            p->goal = 5;
        break;
    case 15:
        head = glance(w, i);
        if (i->guard_flags & ALERT)
            p->goal = 16;
        break;
    case 16:
        if (p->frame == w->animations[p->animation].base) {
            Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
            if (q.valid && q.sector >= 0)
                tr5_trigger_heavy(w, p, w->rooms[q.room].sectors[q.sector].data, 0);
        }
        if (last)
            p->yaw = (int16_t)(p->yaw - 16384);
        break;
    case 31:
    case 30:
        if (p->state == 31)
            p->goal = 30;
        i->max_turn = 910;
        if (jump || a.distance < 0x100000 || !blocked || i->hit_status)
            p->goal = 1;
        break;
    }
    tr5_creature_aim(i, yaw, pitch, head, 0);
    return shot;
}

/* PC 45b840. The armed crew draw on a turn or from idle, then use
   the ordinary aim/fire and walking states without the guard cover test. */
int tr5_armed_crew_decide(Tr5Motion *w, Tr5Item *i, Tr5EnemyInfo a, int fire, int same, int jump) {
    Tr5Player *p = &i->pose;
    int behind = abs(a.angle) > 0x5000;
    int frame = p->frame - w->animations[p->animation].base;
    int head = 0, yaw = 0, pitch = 0;
    switch (p->state) {
    case 1:
        i->attack = i->max_turn = 0;
        head = a.angle;
        if (a.ahead && i->ai_mode != SENTRY) {
            yaw = a.angle >> 1;
            pitch = a.pitch;
        }
        if (i->ai_mode == SENTRY)
            head = glance(w, i);
        else if (i->swap_mesh == 0x2400)
            p->goal = behind ? 2 : 37;
        else if (fire)
            p->goal = a.distance < 0x1000000 || !same ? 4 : 5;
        else if (jump) {
            tr5_creature_animation(w, i, 41, 26);
            p->goal = jump;
        } else
            p->goal = !i->mood ? 1 : a.distance < 0x900000 ? 5 : 7;
        break;
    case 2:
    case 32:
    case 37:
        i->max_turn = 0;
        if (p->state == 37)
            p->yaw = (int16_t)(p->yaw + (a.angle < 0 ? -364 : 364));
        else {
            p->yaw = (int16_t)(p->yaw + (a.angle < 0 ? 364 : -364));
            if (p->frame == w->animations[p->animation].end)
                p->yaw = (int16_t)(p->yaw + 32768);
        }
        if (frame == 16 && i->swap_mesh == 0x2400)
            i->swap_mesh = 0x80;
        break;
    case 3:
    case 4:
    case 5:
    case 7: {
        int shot = tr5_guard_decide(w, i, a, fire, same, 0, jump);
        if (p->state == 4 && !fire && behind)
            p->goal = 32;
        return shot;
    }
    }
    tr5_creature_aim(i, yaw, pitch, head, 0);
    return 0;
}

/* 4783c3. Hiding after a hit takes precedence over rolling for a shot. */
int tr5_sniper_decide(Tr5Motion *w, Tr5Item *i, int visible) {
    Tr5Player *p = &i->pose;
    switch (p->state) {
    case 1:
        i->mesh_bits = 0;
        if (visible)
            p->goal = 2;
        break;
    case 2:
        i->mesh_bits = UINT32_MAX;
        break;
    case 3:
        i->attack = 0;
        if (!visible || (i->hit_status && (tr5_random_control(w) & 1)))
            p->goal = 5;
        else if (!(tr5_random_control(w) & 31))
            p->goal = 4;
        break;
    case 4:
        if (!i->attack) {
            i->attack = 1;
            i->fired = 2;
            return 1;
        }
        break;
    }
    return 0;
}

/* PC 478250. Fixed heading, upper body tracks Lara independently. */
static void sniper_tick(Tr5Motion *w, Tr5Item *i, Tr5Player *lara) {
    Tr5Player *p = &i->pose;
    int yaw = 0, pitch = 0;
    i->max_turn = 0;
    if (p->health <= 0) {
        p->health = 0;
        if (p->state != 6)
            tr5_creature_animation(w, i, 5, 6);
    } else {
        Tr5EnemyInfo a = tr5_enemy_info(w, i, lara);
        if (a.ahead) {
            yaw = a.angle >> 1;
            pitch = a.pitch;
        }
        int visible = lara->health > 0 && a.distance < 0x4000000 &&
                      abs((int16_t)(a.angle - i->aim[2])) < 8192 && tr5_creature_sight(w, p, lara, 768);
        if (tr5_sniper_decide(w, i, visible)) {
            if (tr5_enemy_targetable(w, i, lara, a))
                tr5_enemy_shoot(w, lara, a, 100);
            tr5_shot_scenery(w, lara, p);
        }
    }
    tr5_creature_aim(i, yaw, pitch, yaw, 0);
    tr5_creature_move(w, i, 0);
    i->hit_status = 0;
}

void tr5_guard_tick(Tr5Motion *w, Tr5Item *i, Tr5Player *lara) {
    if (!i->active || (i->flags & 0x8000) || !tr5_creature_enable(w->objects, i, 0))
        return;
    i->status = 1;
    if (i->fired)
        i->fired--;
    if (i->object == TR5_SNIPER) {
        sniper_tick(w, i, lara);
        return;
    }
    Tr5Player *p = &i->pose;
    if (p->health <= 0) {
        tr5_guard_death(w, i, lara);
        return;
    }
    if (i->guard_flags & ALERT)
        i->ai_mode = 0;
    int jump = gap(w, p, lara);
    Tr5EnemyInfo a = tr5_enemy_info(w, i, lara);
    alert_guards(w, i, lara, a);
    int fire = tr5_enemy_targetable(w, i, lara, a);
    int same = tr5_creature_same_zone(w, p, lara);
    int crew = i->object == TR5_ARMED_CREW;
    int shot = crew ? tr5_armed_crew_decide(w, i, a, fire, same, jump)
                    : tr5_guard_decide(w, i, a, fire, same, !tr5_creature_sight(w, p, lara, 384), jump);
    if (shot && fire) {
        tr5_enemy_shoot(w, lara, a, crew ? 35 : w->objects->script.file_id > 10 ? 60 : 30);
        tr5_shot_scenery(w, lara, p);
    }
    if (p->state >= 26 && p->state <= 29) {
        tr5_item_animate(w, i);
        Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
        if (q.valid)
            p->room = q.room;
    } else
        tr5_creature_move(w, i, 0);
    i->hit_status = 0;
}
