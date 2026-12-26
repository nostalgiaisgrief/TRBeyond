#include "tr5_creature.h"
#include "../objects/tr5_objects_internal.h"
#include <limits.h>
#include <stdlib.h>

/* PC 428940 changes current state without overwriting the generic goal. */
void tr5_dog_start(const Tr5Motion *w, Tr5Item *i) {
    if (!i->active)
        i->status = 3;
    /* 43b670 starts the loading bay dogs standing, or waking if triggered. */
    if (i->object == TR5_HOUND) {
        tr5_creature_animation(w, i, i->trigger ? 1 : 8, 1);
        if (i->trigger)
            i->status = (i->status + 1) & 3;
    } else if (i->trigger) {
        tr5_creature_animation(w, i, 6, 5);
        i->status = (i->status + 1) & 3;
    } else
        tr5_creature_animation(w, i, 10, 6);
    i->hidden = 0;
}
static void bite(Tr5Item *i, Tr5Player *lara, int latch, int damage) {
    if (i->attack != latch && (i->touch & 0x122000)) {
        lara->health = (int16_t)(lara->health - damage);
        i->attack = (int16_t)latch;
    }
}
/* 428a10. CreatureTurn uses the old turn limit before this dispatch. */
void tr5_dog_decide(Tr5Motion *w, Tr5Item *i, Tr5Player *lara, int distance, int ahead) {
    Tr5Player *p = &i->pose;
    if (p->health <= 0) {
        if (p->state != 10)
            tr5_creature_animation(w, i, 13, 10);
        return;
    }
    int r;
    switch (p->state) {
    case 1:
        i->max_turn = 546;
        if (i->mood)
            p->goal = 2;
        else {
            r = tr5_random_control(w);
            if (r < 768)
                i->required = 4;
            else if (r < 1536)
                i->required = 5;
            if (r < 2816)
                p->goal = 3;
        }
        break;
    case 2:
        i->max_turn = 1092;
        if (!i->mood)
            p->goal = 3;
        else if (distance < 0x90000)
            p->goal = 8;
        break;
    case 3:
        i->max_turn = i->attack = 0;
        if (!i->mood) {
            if (i->required)
                p->goal = i->required;
            else {
                r = tr5_random_control(w);
                if (r < 768)
                    p->goal = 4;
                else if (r < 1536)
                    p->goal = 5;
                else if (r < 0x2600)
                    p->goal = 1;
            }
        } else
            p->goal = i->mood == 2 || distance >= 0x1c639 || !ahead ? 2 : 7;
        break;
    case 4:
    case 5:
    case 6:
        if (i->mood || tr5_random_control(w) < (p->state == 4 ? 1280 : p->state == 5 ? 256 : 512))
            p->goal = 3;
        break;
    case 7:
        i->max_turn = 91;
        if (ahead)
            bite(i, lara, 1, 30);
        p->goal = distance > 0x1c639 && distance < 0x718e4 ? 9 : 3;
        break;
    case 8:
        bite(i, lara, 2, 80);
        if (distance < 0x1c639)
            p->goal = 7;
        else if (distance < 0x718e4)
            p->goal = 9;
        break;
    case 9:
        i->max_turn = 1092;
        bite(i, lara, 3, 50);
        if (distance < 0x1c639)
            p->goal = 7;
        break;
    }
}
/* PCTomb5 43b730. Object 85 has a different animation graph and
   does damage on each frame of contact, unlike Rome's latched bites. */
void tr5_hound_decide(Tr5Motion *w, Tr5Item *i, Tr5Player *lara, Tr5EnemyInfo a, int targeted) {
    Tr5Player *p = &i->pose;
    if (p->health <= 0) {
        static const int death[] = {20, 21, 22, 20};
        if (p->animation == w->objects->object_animations[i->object] + 1)
            p->health = 24;
        else if (p->state != 11)
            tr5_creature_animation(w, i, death[tr5_random_control(w) & 3], 11);
        return;
    }
    int r = tr5_random_control(w);
    int frame = p->frame - w->animations[p->animation].base;
    switch (p->state) {
    case 0:
    case 8:
        if (i->mood && i->ai_mode != 8)
            p->goal = 1;
        else {
            i->max_turn = 0;
            i->attack = (int16_t)(i->attack + 1);
            if (i->attack > 300 && r < 128)
                p->goal = 1;
        }
        break;
    case 9:
        if (i->required) {
            p->goal = i->required;
            break;
        }
        /* fall through */
    case 1:
        i->max_turn = 0;
        if (p->state == 9 && r < 128)
            p->goal = 1;
        else if (i->mood == 2) {
            if (!targeted && a.ahead && !i->hit_status)
                p->goal = 1;
            else {
                i->required = 3;
                p->goal = 9;
            }
        } else if (!i->mood) {
            i->attack = 0;
            i->max_turn = 182;
            if (r < 256 && (i->ai_mode & 8) && p->state == 1)
                p->goal = 8;
            else if (r < 4096)
                p->goal = p->state == 1 ? 2 : 1;
            else if (!(r & 31))
                p->goal = 7;
        } else {
            i->required = 3;
            if (p->state == 1)
                p->goal = 9;
        }
        break;
    case 2:
        i->max_turn = 546;
        p->goal = !i->mood && r < 256 ? 1 : 5;
        break;
    case 3:
        i->max_turn = 1092;
        if (i->mood == 2) {
            if (!targeted && a.ahead)
                p->goal = 9;
        } else if (!i->mood)
            p->goal = 9;
        else if (a.bite && a.distance < 0x100000)
            p->goal = 6;
        else if (a.distance < 0x240000) {
            i->required = 5;
            p->goal = 9;
        }
        break;
    case 5:
        i->max_turn = 546;
        if (!i->mood)
            p->goal = 9;
        else if (i->mood == 2)
            p->goal = 3;
        else if (a.bite && a.distance < 0x1c639) {
            p->goal = 12;
            i->required = 5;
        } else if (a.distance > 0x240000 || i->hit_status)
            p->goal = 3;
        break;
    case 6:
        if (a.bite && (i->touch & 0x6648) && frame >= 4 && frame <= 14) {
            tr5_blood_rng(w, 2);
            lara->health -= 20;
        }
        p->goal = 3;
        break;
    case 12:
        if (a.bite && (i->touch & 0x48) && ((frame >= 9 && frame <= 12) || (frame >= 22 && frame <= 25))) {
            tr5_blood_rng(w, 2);
            lara->health -= 10;
        }
        break;
    }
}

static void hound_tick(Tr5Motion *w, Tr5Item *i, Tr5Player *lara) {
    Tr5EnemyInfo a = {0};
    if (i->pose.health > 0) {
        a = tr5_enemy_info(w, i, lara);
        if ((i->guard_flags & 1) || (a.distance < 0x900000 && !(i->ai_mode & 8))) {
            for (int k = 0; k < 5; k++) {
                int slot = w->objects->slots[k];
                if (slot && w->objects->items[slot - 1].object == TR5_HOUND)
                    w->objects->items[slot - 1].guard_flags |= 1;
            }
            i->ai_mode &= ~8;
        }
    }
    int look = a.ahead && i->pose.state != 0 && i->pose.state != 7 && i->pose.state != 8;
    tr5_hound_decide(w, i, lara, a, lara->weapon.target == i - w->objects->items + 1);
    tr5_creature_aim(i, look ? a.angle : 0, look ? a.pitch : 0, 4 * a.turn, 0);
    i->touch = 0;
    i->hit_status = 0;
    tr5_creature_move(w, i, 0);
}

void tr5_dog_tick(Tr5Motion *w, Tr5Item *i, Tr5Player *lara) {
    if (!i->active || (i->flags & 0x8000) || !tr5_creature_enable(w->objects, i, 0))
        return;
    i->status = 1;
    if (i->object == TR5_HOUND) {
        hound_tick(w, i, lara);
        return;
    }
    Tr5Player *p = &i->pose;
    int lean = 0, distance = INT_MAX, ahead = 0;
    if (p->health > 0) {
        /* CreatureAIInfo 4086c0 uses a 50-unit pivot and predicts 14 ticks. */
        int dx = lara->x - p->x + mul_shift(tr5_sin(w, lara->move_angle), lara->speed * 14, 14) -
                 mul_shift(tr5_sin(w, p->yaw), 50, 14);
        int dz = lara->z - p->z + mul_shift(tr5_cos(w, lara->move_angle), lara->speed * 14, 14) -
                 mul_shift(tr5_cos(w, p->yaw), 50, 14);
        if (abs(dx) <= 32000 && abs(dz) <= 32000)
            distance = dx * dx + dz * dz;
        ahead = abs((int16_t)(tr5_angle(w, dz, dx) - p->yaw)) < 16384;
        int x = 0, z = 0;
        int reachable = lara->health > 0 && tr5_creature_route(w, p, lara, &x, &z);
        if (lara->health <= 0)
            i->mood = 0;
        else if (i->mood == 1) {
            if (i->hit_status && (tr5_random_control(w) < 2048 || !reachable))
                i->mood = 3;
            else if (!reachable && distance > 6144)
                i->mood = 0;
        } else if (reachable)
            i->mood = distance < 0x900000 ? 1 : 3;
        int rotation = reachable ? tr5_creature_turn(w, p, x, z, i->max_turn) : 0;
        if (p->state == 2)
            lean = rotation;
    }
    tr5_dog_decide(w, i, lara, distance, ahead);
    i->touch = 0;
    i->hit_status = 0;
    tr5_creature_move(w, i, lean);
}
