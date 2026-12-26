#include "tr5_creature.h"
#include "../objects/tr5_objects_internal.h"
#include "../player/tr5_combat.h"
#include <math.h>
#include <stdlib.h>

/* The heavy trigger belongs to the original tile, even after the actor moves. */
void tr5_spawn_trigger(Tr5Motion *w, Tr5Item *i, Tr5Player *lara) {
    Tr5Query q = tr5_query(w, i->spawn_room, i->spawn_x, i->spawn_y, i->spawn_z);
    if (q.valid && q.sector >= 0)
        tr5_trigger_heavy(w, lara, w->rooms[q.room].sectors[q.sector].data, 0);
}
/* 43bea0 and 46bb00. */
void tr5_rome_boss_start(const Tr5Motion *w, Tr5Item *i) {
    Tr5Player *p = &i->pose;
    if (i->object == TR5_SERPENT) {
        tr5_creature_animation(w, i, 0, 0);
        p->goal = 0;
        p->frame = (int16_t)(p->frame + 30 * i->trigger);
        p->z += i->trigger == 1 ? 384 : i->trigger == 2 ? -384 : 0;
        p->yaw = 16384;
        p->x -= 256;
    } else {
        tr5_creature_animation(w, i, 16, 13);
        p->goal = 13;
        i->status = 0;
        p->x += mul_shift(tr5_sin(w, p->yaw + 16384), 486, 14);
        p->z += mul_shift(tr5_cos(w, p->yaw + 16384), 486, 14);
    }
}
/* 43bf70: normal gunfire sets hit_status only. Vulnerability depends on pose. */
void tr5_serpent_decide(Tr5Motion *w, Tr5Item *i, Tr5Player *lara, Tr5EnemyInfo a) {
    Tr5Player *p = &i->pose;
    if (p->health <= 0) {
        p->health = 0;
        if (p->state != 11)
            tr5_creature_animation(w, i, 15, 11);
        if (!((p->frame - w->animations[p->animation].base) & 7) && i->charges < 12) {
            i->mesh_bits &= ~(1u << (11 - i->charges));
            i->charges++;
        }
        return;
    }
    if (p->state != 5 && p->state != 10 && p->state != 11)
        p->yaw = (int16_t)(p->yaw + clamp(a.angle, -182, 182));
    int tiles = (int)sqrt((double)a.distance) / 1024;
    int scale = lara->weapon.type == 4 ? 3 : 1;
    switch (p->state) {
    case 0:
        i->max_turn = 182;
        i->attack = 0;
        if (a.distance < 0x310000 || !(tr5_random_control(w) & 31))
            p->goal = 6;
        else if (a.distance < 0x400000 || !(tr5_random_control(w) & 31))
            p->goal = 1;
        else if (!(tr5_random_control(w) & 15))
            p->goal = 2;
        break;
    case 6:
        i->max_turn = 182;
        i->attack = 0;
        p->goal = a.distance < 0x90000 ? 7 : a.distance < 0x190000 ? 8 : a.distance < 0x310000 ? 9 : 0;
        break;
    case 2:
        i->max_turn = 0;
        if (i->hit_status && (tr5_random_control(w) & 15) < (6 - tiles) * scale && a.distance < 0x6400000) {
            p->health = (int16_t)(p->health - (6 - tiles) * scale);
            p->goal = 4;
        }
        break;
    case 1:
    case 7:
    case 8:
    case 9:
        i->max_turn = 0;
        if (i->attack)
            break;
        if (i->touch & 0x400) {
            lara->health = (int16_t)(lara->health - 120);
            i->attack = 1;
        }
        if (i->hit_status && a.distance < 0x310000) {
            p->health = (int16_t)(p->health - (5 - tiles) * scale);
            p->goal = 4;
        }
        break;
    }
}
/* 46bc10. Armour thresholds are checked in descending damage priority,
 one reaction per tick, before the death dispatch. */
static void armour(const Tr5Motion *w, Tr5Item *i) {
    int hp = i->pose.health;
    uint32_t bits = i->damage_bits;
    if (hp < 1 && !(bits & 0x10000))
        bits |= 0x10000;
    else if (hp < 75 && !(bits & 0x100))
        bits |= 0x100;
    else if (hp < 150 && !(bits & 0x400))
        bits |= 0x400;
    else if (hp < 225 && !(bits & 16))
        bits |= 16;
    if (bits != i->damage_bits) {
        i->damage_bits = bits;
        tr5_creature_animation(w, i, 5, 6);
        i->pose.goal = 6;
    }
}
void tr5_statue_decide(Tr5Motion *w, Tr5Item *i, Tr5Player *lara, Tr5EnemyInfo a, int targetable) {
    Tr5Player *p = &i->pose;
    int frame = p->frame - w->animations[p->animation].base;
    if (p->health <= 0) {
        p->health = 0;
        if (p->state != 11)
            tr5_creature_animation(w, i, 14, 11);
        else {
            if (frame > 54 && frame < 74 && i->touch)
                lara->health = (int16_t)(lara->health - 40);
            if (p->frame == w->animations[p->animation].end)
                tr5_spawn_trigger(w, i, lara);
        }
        return;
    }
    i->max_turn = 0;
    switch (p->state) {
    case 1:
        i->attack = 0;
        if (i->mood != 1)
            p->goal = 7;
        else
            i->max_turn = 364;
        if (!(tr5_random_control(w) & 31) && (a.distance > 0x100000 || i->mood != 1))
            break;
        if (abs(a.angle) > 20480)
            p->goal = 10;
        else if (a.ahead && a.distance < 0x100000) {
            if (!(tr5_random_control(w) & 3) && a.bite)
                p->goal = 3;
            else
                p->goal = (tr5_random_control(w) & 1) ? 4 : 5;
        } else if (!i->charges) {
            p->goal = 2;
            i->charges = 5;
        } else if (i->trigger == 1 && targetable && (tr5_random_control(w) & 1))
            p->goal = 12;
        else
            p->goal = !i->trigger && a.distance < 0x640000 && a.bite ? 3 : 7;
        break;
    case 7:
        i->attack = 0;
        if (i->mood == 1)
            i->max_turn = 1274;
        else
            p->yaw = (int16_t)(p->yaw + clamp(a.angle, -364, 364));
        if (a.distance < 0x100000)
            p->goal = 1;
        else if (a.bite && a.distance < 0x310000)
            p->goal = 9;
        else if (i->trigger == 1 && targetable && !(tr5_random_control(w) & 3))
            p->goal = 1;
        else
            p->goal = !i->trigger && a.distance < 0x640000 ? 1 : 7;
        break;
    case 3:
    case 4:
    case 5:
    case 9:
        p->yaw = (int16_t)(p->yaw + clamp(a.angle, -364, 364));
        if (frame > 10 && !i->attack && (i->touch & 0xc000)) {
            lara->health = (int16_t)(lara->health - 200);
            i->attack = 1;
        }
        if (!i->trigger && p->state == 3 && frame == 34 && i->charges)
            i->charges--;
        break;
    case 10:
        i->attack = 0;
        p->yaw = (int16_t)(p->yaw + (a.angle < 0 ? 364 : -364));
        if (p->frame == w->animations[p->animation].end)
            p->yaw = (int16_t)(p->yaw + 32768);
        break;
    case 12:
        i->attack = 0;
        if (frame == 34 && i->charges)
            i->charges--;
        break;
    }
}
void tr5_rome_boss_tick(Tr5Motion *w, Tr5Item *i, Tr5Player *lara) {
    Tr5EnemyInfo a = {0};
    if (i->object == TR5_STATUE)
        armour(w, i);
    if (i->pose.health > 0) {
        if (i->object == TR5_SERPENT)
            i->max_turn = 0;
        a = tr5_enemy_info(w, i, lara);
    }
    Tr5Player *p = &i->pose;
    int frame = p->frame - w->animations[p->animation].base;
    if (i->object == TR5_SERPENT) {
        int previous = i->charges;
        tr5_serpent_decide(w, i, lara, a);
        if (p->state == 3 && frame == 0)
            tr5_launch_missile(w, i);
        if (p->state == 11 && i->charges != previous) {
            int pos[3];
            if (tr5_actor_point(w, i, 12 - i->charges, 0, 0, 0, pos))
                tr5_impact(w->objects, pos[0], pos[1], pos[2], 0);
        }
        /* 43c10a..43c130 and 43c4bd. The neck and head counter-rotate. */
        int yaw = p->state == 12 || p->health <= 0 ? 0 : a.angle >> 1;
        tr5_creature_aim(i, -yaw, yaw, p->state == 12 || p->health <= 0 ? 0 : -a.pitch, yaw);
    } else {
        tr5_statue_decide(w, i, lara, a,
                          i->pose.health > 0 && i->trigger == 1 && tr5_enemy_targetable(w, i, lara, a));
        if (p->health > 0) {
            if (!i->trigger && p->state == 3 && frame == 34) {
                int pos[3];
                if (tr5_actor_point(w, i, 14, -40, 64, 360, pos))
                    tr5_wave(w->objects, pos[0], p->y - 64, pos[2], 16, 160, 96, 48, 1, 0x004080);
            }
            if (p->state == 12 && frame == 34)
                tr5_launch_missile(w, i);
            if ((p->state == 3 || p->state == 4 || p->state == 5 || p->state == 9) && frame > 10) {
                int pos[3];
                if (tr5_actor_point(w, i, 16, 0, 0, 0, pos))
                    tr5_statue_break(w, lara, p->room, pos[0], pos[1], pos[2]);
            }
            int yaw = a.ahead ? a.angle >> 1 : 0;
            tr5_creature_aim(i, yaw, a.ahead ? a.pitch : 0, p->state == 1 ? a.angle : yaw, 0);
        }
    }
    int lean = 0;
    if (i->object == TR5_SERPENT && p->health > 0 && p->state != 5 && p->state != 10 && p->state != 11)
        lean = i->trigger == 1 ? -512 : i->trigger == 2 ? 512 : 0;
    tr5_creature_move(w, i, lean);
}
