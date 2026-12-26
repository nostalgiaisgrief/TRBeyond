#include "tr5_creature.h"
#include "../objects/tr5_objects_internal.h"
#include <stdlib.h>

/* PC 410a60. The cook starts working, turns around on alert and can
   land only one knife hit per swing. */
void tr5_chef_tick(Tr5Motion *w, Tr5Item *i, Tr5Player *lara) {
    if (!i->active || (i->flags & 0x8000) || !tr5_creature_enable(w->objects, i, 0))
        return;
    Tr5Player *p = &i->pose;
    Tr5EnemyInfo a = tr5_enemy_info(w, i, lara);
    i->status = 1;
    i->max_turn = 0;
    switch (p->state) {
    case 1:
        if (abs(lara->y - p->y) < 1024 && a.distance < 0x240000 &&
            (i->touch || lara->speed > 15 || i->hit_status ||
             (lara->health > 0 && abs((int16_t)(a.angle - i->aim[2])) < 8192 &&
              tr5_creature_sight(w, p, lara, 768)))) {
            p->goal = 2;
            i->guard_flags |= 1;
        }
        break;
    case 2:
        p->yaw = (int16_t)(p->yaw + (a.angle < 0 ? 364 : -364));
        if (p->frame == w->animations[p->animation].end)
            p->yaw = (int16_t)(p->yaw + 32768);
        break;
    case 3:
        p->yaw = (int16_t)(p->yaw + clamp(a.angle, -364, 364));
        if (!i->attack && (i->touch & 0x2000) && p->frame > w->animations[p->animation].base + 10) {
            lara->health -= 80;
            i->attack = 1;
        }
        break;
    case 4:
        i->attack = 0;
        i->max_turn = 364;
        if (a.distance < 0x718e4) {
            if (a.bite)
                p->goal = 3;
        } else if (abs(a.angle) > 0x5000)
            p->goal = 2;
        else if (i->mood == 1)
            p->goal = 5;
        break;
    case 5:
        i->max_turn = 1274;
        if (a.distance < 0x718e4 || abs(a.angle) > 0x5000 || i->mood != 1)
            p->goal = 4;
        break;
    }
    int yaw = a.ahead ? a.angle >> 1 : 0;
    tr5_creature_aim(i, yaw, a.ahead ? a.pitch : 0, yaw, 0);
    i->touch = i->hit_status = 0;
    tr5_creature_move(w, i, 0);
}

/* 41b6ca and 41ad60. The floor trigger first requests the inventory.
   Recheck the creature slot when the player confirms the crowbar. */
void tr5_chef_action(Tr5Motion *w, Tr5Player *p, unsigned input) {
    Tr5Objects *o = w->objects;
    o->cut_request = 0;
    Tr5Query feet = tr5_query(w, p->room, p->x, p->y, p->z);
    for (int k = 0; k < 5; ++k) {
        if (!o->slots[k])
            continue;
        Tr5Item *i = &o->items[o->slots[k] - 1];
        Tr5Player *q = &i->pose;
        if (i->object != TR5_CHEF || (i->guard_flags & 1) || q->state != 1 || !feet.valid || q->room != feet.room ||
            abs(q->x - p->x) >= 1024 || abs(q->z - p->z) >= 1024 || abs(q->y - p->y) >= 256)
            continue;
        if (p->selected_inventory == 240) {
            o->cut_request = 2;
            p->selected_inventory = -1;
        } else if ((input & TR5_ACTION) && !p->gun_status && p->state == 2 && p->animation == 103 &&
                   p->selected_inventory < 0 && o->inventory[240])
            p->inventory_request = 240;
        return;
    }
}
