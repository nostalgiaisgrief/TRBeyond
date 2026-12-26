#include "tr5_creature.h"
#include "../objects/tr5_objects_internal.h"
#include <stdlib.h>

int tr5_rome_actor(int id) {
    return id == TR5_GUNMAN || id == TR5_DUAL_GUNMAN || id == TR5_LION || id == TR5_GLADIATOR ||
           id == TR5_STATUE || id == TR5_SERPENT;
}
void tr5_rome_start(const Tr5Motion *w, Tr5Item *i) {
    if (!i->active)
        i->status = 3;
    i->hidden = 0;
    i->spawn_room = i->pose.room;
    i->spawn_x = (i->pose.x & ~1023) + 512;
    i->spawn_y = i->pose.y;
    i->spawn_z = (i->pose.z & ~1023) + 512;
    if (i->object == TR5_STATUE || i->object == TR5_SERPENT) {
        tr5_rome_boss_start(w, i);
        return;
    }
    tr5_creature_animation(w, i, 0, 1);
    i->pose.goal = 1;
    if (i->object == TR5_GUNMAN || i->object == TR5_DUAL_GUNMAN)
        tr5_gunman_start(i);
}

/* 45ad00. Both attacks latch via required state until the lion returns to idle. */
void tr5_lion_decide(Tr5Motion *w, Tr5Item *i, Tr5Player *lara, Tr5EnemyInfo a) {
    Tr5Player *p = &i->pose;
    if (p->health <= 0) {
        p->health = 0;
        if (p->state != 5)
            tr5_creature_animation(w, i, 7 + (tr5_random_control(w) & 1), 5);
        return;
    }
    int contact = (i->touch & 0x200048) != 0;
    switch (p->state) {
    case 1:
        i->max_turn = 0;
        if (i->required)
            p->goal = i->required;
        else if (!i->mood) {
            if (!(tr5_random_control(w) & 63))
                p->goal = 2;
        } else if (a.ahead && contact)
            p->goal = 7;
        else
            p->goal = a.ahead && a.distance < 0x100000 ? 4 : 3;
        break;
    case 2:
        i->max_turn = 364;
        if (i->mood)
            p->goal = 1;
        else if (tr5_random_control(w) < 128) {
            i->required = 6;
            p->goal = 1;
        }
        break;
    case 3:
        i->max_turn = 910;
        if (!i->mood || (a.ahead && (contact || a.distance < 0x100000)))
            p->goal = 1;
        else if (i->mood != 2 && tr5_random_control(w) < 128) {
            i->required = 6;
            p->goal = 1;
        }
        break;
    case 4:
    case 7:
        if (p->state == 7)
            i->max_turn = 182;
        if (!i->required && contact) {
            lara->health = (int16_t)(lara->health - (p->state == 4 ? 200 : 60));
            i->required = 1;
        }
        break;
    }
}

/* 436700, ground combat against Lara. */
void tr5_gladiator_decide(Tr5Motion *w, Tr5Item *i, Tr5Player *lara, Tr5EnemyInfo a) {
    Tr5Player *p = &i->pose;
    if (p->health <= 0) {
        p->health = 0;
        if (p->state != 6)
            tr5_creature_animation(w, i, 16, 6);
        return;
    }
    int targeted = lara->weapon.target == (int)(i - w->objects->items) + 1;
    switch (p->state) {
    case 1:
        i->max_turn = i->mood ? 364 : 0;
        i->attack = 0;
        if (!(tr5_random_control(w) & 31) && (a.distance > 0x100000 || i->mood != 1))
            break;
        if (i->mood == 2)
            p->goal = targeted || !a.ahead || i->hit_status ? 2 : 1;
        else if (!i->mood) {
            if (i->required)
                p->goal = i->required;
            else if (!(tr5_random_control(w) & 63))
                p->goal = 2;
        } else if (a.bite && a.distance < 0xa3c29)
            p->goal = (tr5_random_control(w) & 1) ? 8 : 9;
        else
            p->goal = 2;
        break;
    case 2:
        i->attack = 0;
        i->max_turn = i->mood ? 1274 : 364;
        if (i->mood == 2)
            p->goal = 3;
        else if (!i->mood) {
            if (!(tr5_random_control(w) & 63))
                p->goal = 1;
        } else if (a.distance < 0x100000)
            p->goal = 1;
        else if (a.bite && a.distance < 0x400000)
            p->goal = 11;
        else if (!a.ahead || a.distance > 0x240000)
            p->goal = 3;
        break;
    case 3:
        i->max_turn = 2002;
        if (i->mood == 2) {
            if (!targeted && a.ahead)
                p->goal = 1;
        } else if (!i->mood)
            p->goal = 2;
        else if (a.distance < 0x240000)
            p->goal = a.bite ? 10 : 2;
        break;
    case 4:
        if (i->hit_status || !targeted || !(tr5_random_control(w) & 127))
            p->goal = 1;
        break;
    case 5:
        if (!targeted)
            p->goal = 1;
        break;
    case 8:
    case 9:
    case 10:
    case 11:
        i->max_turn = 0;
        p->yaw = (int16_t)(p->yaw + clamp(a.angle, -1274, 1274));
        if ((unsigned)p->animation < w->na && p->frame > w->animations[p->animation].base + 10 &&
            !i->attack && (i->touch & 0x6000)) {
            lara->health = (int16_t)(lara->health - 120);
            i->attack = 1;
        }
        break;
    }
}
void tr5_rome_tick(Tr5Motion *w, Tr5Item *i, Tr5Player *lara) {
    if (!i->active || (i->flags & 0x8000) || !tr5_creature_enable(w->objects, i, 0))
        return;
    i->status = 1;
    if (i->object == TR5_STATUE || i->object == TR5_SERPENT)
        tr5_rome_boss_tick(w, i, lara);
    else if (i->object == TR5_GUNMAN || i->object == TR5_DUAL_GUNMAN)
        tr5_gunman_tick(w, i, lara);
    else {
        Tr5EnemyInfo a = {0};
        if (i->pose.health > 0)
            a = tr5_enemy_info(w, i, lara);
        int lean = i->pose.state == 3 ? a.turn : 0;
        if (i->object == TR5_LION)
            tr5_lion_decide(w, i, lara, a);
        else {
            tr5_gladiator_decide(w, i, lara, a);
            lean /= 2;
        }
        tr5_creature_move(w, i, lean);
    }
    i->touch = 0;
    i->hit_status = 0;
}
