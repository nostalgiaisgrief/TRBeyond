#include "tr5_creature.h"
#include "../objects/tr5_objects_internal.h"
#include "../player/tr5_combat.h"
#include <stdlib.h>
#include <string.h>

enum { GUARD = 1, ESCAPE = 2 };
/* 469f70. The four offsets use different angular windows. */
void tr5_gunman_start(Tr5Item *i) {
    if (!i->trigger)
        return;
    i->marker_id = (int16_t)i->trigger;
    Tr5Player *p = &i->pose;
    int yaw = p->yaw;
    if (yaw > 4096 && yaw < 28672)
        p->x += 384;
    else if (yaw < -4096 && yaw > -28672)
        p->x -= 384;
    if (abs(yaw) < 8192)
        p->z += 384;
    else if (abs(yaw) > 20480)
        p->z -= 384;
}
/* 40c070 and 40be02. AI_FOLLOW markers are 24-byte records after the items. */
static int escape_target(Tr5Motion *w, Tr5Item *i, Tr5Player *lara, Tr5Player *dest) {
    Tr5Span markers = w->objects->ai_markers;
    for (unsigned j = 0; j < markers.count; j++) {
        const uint8_t *data = markers.data + 24 * j;
        int16_t type, tag, flags;
        memcpy(&type, data, 2);
        memcpy(&tag, data + 16, 2);
        if (type != 379 || tag != i->marker_id)
            continue;
        memcpy(&dest->room, data + 2, 2);
        if ((unsigned)dest->room >= w->nr || dest->room == 255)
            continue;
        memcpy(&dest->x, data + 4, 12);
        memcpy(&flags, data + 18, 2);
        memcpy(&dest->yaw, data + 20, 2);
        dest->health = 1;
        if (!tr5_creature_same_zone(w, &i->pose, dest))
            continue;
        if (!(flags & 32)) {
            dest->x += tr5_sin(w, dest->yaw) >> 6;
            dest->z += tr5_cos(w, dest->yaw) >> 6;
        }
        if (abs(dest->x - i->pose.x) >= 640 || abs(dest->y - i->pose.y) >= 640 ||
            abs(dest->z - i->pose.z) >= 640)
            return 1;
        Tr5Query q = tr5_query(w, dest->room, dest->x, dest->y, dest->z);
        if (q.valid && q.sector >= 0)
            tr5_trigger_heavy(w, lara, w->rooms[q.room].sectors[q.sector].data, 0);
        i->reached = 1;
        i->ai_mode = GUARD;
        return 0;
    }
    return 0;
}
static Tr5Point aim_point(const Tr5Motion *w, const Tr5Player *p) {
    int top = tr5_best_bound(w, p, 2), bottom = tr5_best_bound(w, p, 3);
    return (Tr5Point){p->x, p->y + ((3 * top + bottom) >> 2), p->z, p->room};
}
/* 4672f0: gunfire checks the upper quarter of each animated bound. */
int tr5_enemy_targetable(const Tr5Motion *w, Tr5Item *i, const Tr5Player *lara, Tr5EnemyInfo a) {
    if (!a.ahead || a.distance >= 0x4000000 || lara->health <= 0)
        return 0;
    Tr5Point end = aim_point(w, lara);
    return tr5_weapon_los(w, aim_point(w, &i->pose), &end, NULL);
}
/* 467610: motion rejection precedes the accuracy random draw. */
void tr5_enemy_shoot(Tr5Motion *w, Tr5Player *lara, Tr5EnemyInfo a, int damage) {
    int lateral = mul_shift(tr5_sin(w, a.enemy_facing), lara->speed, 14);
    int offset = (int32_t)((uint32_t)lateral << 26) / 300;
    if ((int32_t)((uint32_t)offset * offset + (uint32_t)a.distance) > 0x4000000)
        return;
    if (tr5_random_control(w) < 8192 + (0x4000000 - a.distance) / 3276) {
        lara->health = (int16_t)(lara->health - damage);
        tr5_impact(w->objects, lara->x, lara->y - 384, lara->z, 2);
    }
}
int tr5_gunman_decide(Tr5Motion *w, Tr5Item *i, Tr5EnemyInfo a, int can_fire) {
    Tr5Player *p = &i->pose;
    int flee = i->ai_mode == ESCAPE;
    switch (p->state) {
    case 1:
        if (i->required)
            p->goal = i->required;
        else if (flee)
            p->goal = 3;
        else if (can_fire)
            p->goal = 4;
        else if (i->ai_mode == GUARD || w->objects->script.file_id == 2 || i->marker_id) {
            i->max_turn = 0;
            p->goal = 1;
            p->yaw = (int16_t)(p->yaw + clamp(a.angle, -364, 364));
        } else if (!i->mood)
            p->goal = tr5_random_control(w) < 96 ? 6 : 2;
        else
            p->goal = i->mood == 2 ? 3 : 2;
        break;
    case 2:
        i->max_turn = 1274;
        if (!i->mood && tr5_random_control(w) < 96) {
            i->required = 6;
            p->goal = 1;
        } else if (i->mood == 2 || flee) {
            i->required = 3;
            p->goal = 1;
        } else if (can_fire) {
            i->required = 4;
            p->goal = 1;
        } else if (!a.ahead || a.distance > 0x900000) {
            i->required = 3;
            p->goal = 1;
        }
        break;
    case 3:
        i->max_turn = 2002;
        if (i->reached)
            p->goal = 1;
        else if (flee)
            p->goal = 3;
        else if (!i->mood && tr5_random_control(w) < 96) {
            i->required = 6;
            p->goal = 1;
        } else if (can_fire) {
            i->required = 4;
            p->goal = 1;
        } else if (a.ahead && a.distance < 0x900000) {
            i->required = 2;
            p->goal = 1;
        }
        break;
    case 4:
    case 7:
        i->max_turn = 0;
        p->yaw = (int16_t)(p->yaw + clamp(a.angle, -364, 364));
        if (p->state == 4)
            p->goal = can_fire ? 7 : 1;
        else if ((unsigned)p->animation < w->na && p->frame == w->animations[p->animation].base)
            return i->object == TR5_DUAL_GUNMAN ? 2 : 1;
        break;
    case 6:
        if (i->mood)
            p->goal = 1;
        else if (tr5_random_control(w) < 96) {
            i->required = 2;
            p->goal = 1;
        }
        break;
    }
    return 0;
}
/* 46a080: encounter scripts decide when the gunman can die. */
void tr5_gunman_tick(Tr5Motion *w, Tr5Item *i, Tr5Player *lara) {
    Tr5Player *p = &i->pose;
    if (i->fired)
        i->fired--;
    if (i->trigger) {
        if (w->objects->script.file_id == 2) {
            i->marker_id = 1;
            i->ai_mode = ESCAPE;
        } else
            i->ai_mode = GUARD;
        i->trigger = 0;
    }
    if (p->health <= 40 && !(i->flags & 256)) {
        p->health = 60;
        i->ai_mode = ESCAPE;
    }
    if (p->health <= 0) {
        if (p->state != 5)
            tr5_creature_animation(w, i, i->object == TR5_GUNMAN ? 15 : 12, 5);
        else if (i->object == TR5_GUNMAN && p->frame == w->animations[p->animation].end)
            tr5_spawn_trigger(w, i, lara);
    } else {
        Tr5Player dest = {0};
        int escaping = i->ai_mode == ESCAPE && escape_target(w, i, lara, &dest);
        Tr5EnemyInfo a = tr5_enemy_info(w, i, escaping ? &dest : lara);
        int can_fire = !escaping && tr5_enemy_targetable(w, i, lara, a);
        if (i->ai_mode == GUARD && (i->hit_status || can_fire || (a.distance < 0x400000 && lara->speed > 20)))
            i->ai_mode = 0;
        int count = tr5_gunman_decide(w, i, a, can_fire);
        if (count)
            i->fired = 2;
        for (int k = 0; k < count && can_fire; k++) {
            tr5_enemy_shoot(w, lara, a, 20);
            tr5_shot_scenery(w, lara, p);
        }
        int aiming = (p->state == 4 || p->state == 7);
        int yaw = aiming ? a.angle >> 1 : 0;
        tr5_creature_aim(i, yaw, aiming && a.ahead ? a.pitch : 0, aiming ? yaw : a.ahead ? a.angle : 0, 0);
        if (p->state == 7 && i->mood == 2 && tr5_random_control(w) > 8192)
            i->required = 1;
    }
    tr5_creature_move(w, i, 0);
    /* 46a7bb..46a80b: after reaching the escape marker the second
       level keeps its actor. Elsewhere the game disables AI and kills it. */
    if (i->reached) {
        if (w->objects->script.file_id == 2) {
            p->goal = i->required = 1;
            i->reached = i->ai_mode = i->trigger = 0;
        } else {
            p->health = -16384;
            tr5_creature_release(w->objects, i);
            i->active = i->collidable = 0;
            i->hidden = 1;
            i->status = 3;
        }
    }
}
