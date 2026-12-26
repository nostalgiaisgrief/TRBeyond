#include "tr5_objects_internal.h"
#include <stdlib.h>

/* 488e30 / 4890c0. Closing a trapdoor severs both vertical links.
   Other sector data, including triggers, remains live. */
static void trapdoor(Tr5Motion *w, Tr5Item *i, int open) {
    Tr5Player *p = &i->pose;
    if (open) {
        if (!i->door_sector[0] || !i->door_sector[1])
            return;
        i->door_sector[0]->pit = i->saved[0].pit;
        i->door_sector[1]->sky = i->saved[1].sky;
        i->open = 1;
        return;
    }
    int index;
    Tr5Sector *a = tr5_sector_at(w, p->room, p->x, p->z, 0, &index);
    if (!a)
        return;
    Tr5Room *r = w->rooms + p->room;
    Tr5Sector *top = a, *bottom = a;
    if (p->y == r->bottom && a->pit != 255)
        bottom = tr5_sector_at(w, a->pit, p->x, p->z, 0, &index);
    else if (p->y == r->top && a->sky != 255)
        top = tr5_sector_at(w, a->sky, p->x, p->z, 0, &index);
    else
        return;
    if (!top || !bottom)
        return;
    i->door_sector[0] = top;
    i->door_sector[1] = bottom;
    i->saved[0].pit = top->pit;
    i->saved[1].sky = bottom->sky;
    top->pit = bottom->sky = 255;
    i->open = 0;
}
static const int offset[8] = {0, 0, 512, 0, 0, 0, -512, 0};
/* 43fc30. The pedestal links its pickup, the trigger marker and
   the switch at the second marker by object identity and position. */
static void pedestal_start(Tr5Objects *o, Tr5Item *i) {
    const Tr5Player *marker = NULL;
    i->pedestal_link = i->pedestal_pickup = i->pedestal_switch = -1;
    for (unsigned k = 0; k < o->nitems; k++) {
        Tr5Item *j = o->items + k;
        if (j->object == 394 && j->trigger == 111)
            i->pedestal_link = k;
        if (j->object == 394 && j->trigger == 112)
            marker = &j->pose;
        if (j->object == 187) {
            i->pedestal_pickup = k;
            j->pose.y = i->pose.y - 512;
        }
    }
    if (!marker)
        return;
    for (unsigned k = 0; k < o->nitems; k++) {
        Tr5Item *j = o->items + k;
        if (j->object == 282 && j->pose.x == marker->x && j->pose.y == marker->y && j->pose.z == marker->z) {
            i->pedestal_switch = k;
            break;
        }
    }
}
/* 4067e0. Three separate lifts, followed by a timed hold. */
void tr5_pedestal_tick(Tr5Motion *w, Tr5Item *i) {
    Tr5Objects *o = w->objects;
    if (i->pedestal_pickup < 0 || i->pedestal_link < 0 || i->pedestal_switch < 0)
        return;
    Tr5Item *piece = o->items + i->pedestal_pickup, *link = o->items + i->pedestal_link,
            *button = o->items + i->pedestal_switch;
    if (tr5_trigger_active(i)) {
        if (i->trap_age < 3) {
            if (i->trap_delay < 256) {
                i->trap_delay += 16;
                i->pose.y -= 16;
                piece->pose.y = i->pose.y - 560;
                piece->flags |= 0x20;
                return;
            }
            i->trap_delay = 0;
            if (++i->trap_age == 3) {
                i->trap_age = 4;
                i->trap_delay = i->trigger * 30;
                link->active = link->status = 1;
                link->flags |= 0x3e20;
                button->switch_locked = 1;
                button->flags |= 0x20;
                i->flags &= ~0x3e00;
                return;
            }
        } else if (i->trap_age == 4) {
            i->trap_age = 5;
            i->trap_delay = 0;
            return;
        } else {
            if (i->trap_age == 5 && !i->trap_delay && (piece->flags & 0x8000)) {
                tr5_flip(w, 3);
                o->flip_flags[3] ^= 0x3e00;
                i->trap_delay = 1;
            }
            return;
        }
    } else if (i->trap_age == 4) {
        if (!--i->trap_delay) {
            link->flags = (link->flags & ~0x3e00) | 0x20;
            i->trap_age = 6;
            i->trap_delay = 768;
        }
        return;
    } else if (i->trap_age == 6) {
        i->trap_delay -= 8;
        if (i->trap_delay >= 0) {
            i->pose.y += 8;
            piece->pose.y = i->pose.y - 560;
            piece->flags |= 0x20;
        }
        if (i->trap_delay >= -60)
            return;
        button->switch_locked = 0;
        button->flags |= 0x20;
        i->trap_delay = i->trap_age = 0;
    } else
        return;
    i->active = i->status = 0;
    i->flags &= ~0x3e00;
}
/* 465d00 toggles the enable bit in the level's in-memory floor stream. */
void tr5_marker_tick(Tr5Motion *w, Tr5Item *i) {
    const Tr5Player *p = &i->pose;
    Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
    if (!q.valid)
        return;
    unsigned at = tr5_floor_data(w, &w->rooms[q.room].sectors[q.sector], p->x, p->z);
    while (at && at < w->nfloor) {
        unsigned h = tr5_word(w, at), kind = h & 31;
        if (kind == 20) {
            if (tr5_trigger_active(i))
                w->floor[at] |= 0x20;
            else
                w->floor[at] &= ~0x20;
            return;
        }
        if (h & 0x8000)
            return;
        if (tr5_floor_shape(kind) || tr5_ceiling_shape(kind) || kind == 1)
            at += 2;
        else if (kind == 5 || kind == 6 || kind == 19)
            at++;
        else
            return;
    }
}
/* PC 440320 / 406040. The marker identifies which handle is locked
   until the three lifts finish. The link list includes the switch itself. */
static void winch_links(Tr5Motion *w, Tr5Item *i, int finished) {
    unsigned ids[256];
    unsigned count = tr5_switch_targets(w, &i->pose, ids);
    for (unsigned n = count; n; --n) {
        Tr5Item *target = w->objects->items + ids[n - 1];
        if (target->object != 394)
            continue;
        if (!finished)
            i->winch_room = target->pose.room;
        else {
            target->active = target->status = 1;
            target->flags |= 0x3e00;
        }
    }
    for (unsigned n = count; n; --n) {
        Tr5Item *target = w->objects->items + ids[n - 1];
        if (target->object != 282)
            continue;
        int linked = target->pose.room == i->winch_room;
        if (linked || finished)
            target->switch_locked = linked != finished;
        if (linked && finished)
            target->flags |= 0x20;
    }
}

void tr5_winch_tick(Tr5Motion *w, Tr5Item *i) {
    if (!tr5_trigger_active(i))
        return;
    if (i->trap_age >= 3) {
        tr5_item_animate(w, i);
        return;
    }
    if (i->trap_delay < 256) {
        i->trap_delay += 2;
        i->pose.y -= 2;
        return;
    }
    i->trap_delay = 0;
    if (++i->trap_age == 3)
        winch_links(w, i, 1);
    i->active = i->status = 0;
    i->flags &= ~0x3e00;
}

/* PC 43f3d0 and 405610. The fans push away from either face.
   On shutdown the remaining animation frames scale the force. */
void tr5_fan_tick(Tr5Motion *w, Tr5Item *i, Tr5Player *lara) {
    if (!i->active)
        return;
    tr5_item_animate(w, i);
    Tr5Player *p = &i->pose;
    if (!tr5_trigger_active(i)) {
        Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
        if (q.valid)
            tr5_trigger_heavy(w, lara, tr5_floor_data(w, &w->rooms[q.room].sectors[q.sector], p->x, p->z), 0);
        if (p->state != 1)
            p->goal = 1;
        else if (p->frame == w->animations[p->animation].end)
            return;
    }
    int range = (int16_t)(i->trigger * 1024);
    if (range < 2048)
        range = 3072;
    int b[6];
    for (int n = 0; n < 6; n++)
        b[n] = tr5_frame_bound(w, p, n);
    int x = lara->x - p->x, y = lara->y - p->y, z = lara->z - p->z;
    int local_x = x, local_z = z;
    switch (p->yaw) {
    case -32768:
        local_x = -x;
        local_z = -z;
        break;
    case 16384:
        local_x = -z;
        local_z = x;
        break;
    case -16384:
        local_x = z;
        local_z = -x;
        break;
    }
    if (local_z < b[4] || local_z > b[5])
        return;
    int distance, sign;
    if (i->object == 130) {
        if (local_x < b[0] || local_x > b[1])
            return;
        sign = y > b[3] ? 1 : -1;
        distance = sign > 0 ? y - b[3] : b[2] - y;
    } else {
        if (y < b[2] || y > b[3])
            return;
        int lo = abs(local_x - b[0]), hi = abs(local_x - b[1]);
        distance = lo < hi ? lo : hi;
        if (p->yaw == -32768 || p->yaw == 16384)
            sign = lo < hi ? 1 : -1;
        else
            sign = hi < lo ? 1 : -1;
    }
    if (distance >= range)
        return;
    int force = sign * (range - distance) * 96 / range;
    if (p->state == 1)
        force = force * (w->animations[p->animation].end - p->frame) / 120;
    if (i->object == 130)
        lara->y += force;
    else if (abs(p->yaw) == 16384)
        lara->z += force;
    else
        lara->x += force;
}

void tr5_trap_start(Tr5Motion *w, Tr5Item *i) {
    Tr5Player *p = &i->pose;
    if (i->object == 394)
        tr5_marker_tick(w, i);
    else if (i->object == 389)
        winch_links(w, i, 0);
    else if (i->object == 395)
        pedestal_start(w->objects, i);
    else if (i->object == 105) {
        i->mesh_bits = 1;
        int index;
        Tr5Sector *s = tr5_sector_at(w, p->room, p->x, p->z, 0, &index);
        unsigned data = tr5_floor_data(w, s, p->x, p->z);
        if (data)
            w->objects->platforms[data] = i;
    } else if (i->object == 106 || i->object == 109 || i->object == 111)
        trapdoor(w, i, 0);
    else if (i->object == 117) {
        /* 43d610, placement tables 50a37c and 50a38c. */
        static const int height[8] = {-1024, 0, -512, 0, 0, 0, -512, 0};
        int d = i->trigger & 7;
        i->status = 3;
        i->trap_speed = 1024;
        if (i->trigger & 8) {
            p->pitch = (int16_t)(d * 8192 - 32768);
            p->yaw = 16384;
            p->z -= offset[d];
        } else {
            p->roll = (int16_t)(d * 8192 - 32768);
            p->x += offset[d];
        }
        p->y += height[d];
    }
}
void tr5_floor_trap_tick(Tr5Motion *w, Tr5Item *i) {
    if (i->object != 105) {
        /* 488fa0. Use the resulting animation state, not the requested state. */
        if (tr5_trigger_active(i)) {
            if (i->pose.state == 0 && i->trigger >= 0)
                i->pose.goal = 1;
        } else if (i->pose.state == 1)
            i->pose.goal = 0;
        tr5_item_animate(w, i);
        if (i->pose.state == 1 && !i->open)
            trapdoor(w, i, 1);
        else if (!i->pose.state && i->open)
            trapdoor(w, i, 0);
        return;
    }
    /* 489820. The authored delay expires before the 60-tick collapse. */
    if (i->trigger) {
        i->trigger--;
        return;
    }
    if (!i->trap_age)
        i->mesh_bits = 0xfffffffeu;
    else if (i->trap_age >= 60) {
        i->hidden = 1;
        i->collidable = i->active = 0;
        i->flags |= 0x8000;
        return;
    } else if (i->trap_age >= 52) {
        i->trap_speed += 2;
        i->pose.y += i->trap_speed;
    } else if (!(tr5_random_control(w) % (62 - i->trap_age)))
        i->pose.y += 1 + (tr5_random_control(w) & 3);
    i->trap_age++;
}
/* 48bd90. The hit test uses the original tile centre and animated Lara bounds. */
static int spike_contact(const Tr5Motion *w, const Tr5Item *i, const Tr5Player *p) {
    static const int yoff[8] = {1024, 512, 512, 512, 0, 512, 512, 512};
    int d = i->trigger & 7, x = i->pose.x, z = i->pose.z;
    if (i->trigger & 8)
        z += offset[d];
    else
        x -= offset[d];
    x = (x & ~511) | 512;
    z = (z & ~511) | 512;
    int y = i->pose.y + yoff[d], r = (d & 1) ? 556 : 480;
    if (abs(p->x - x) > 2048 || abs(p->z - z) > 2048)
        return 0;
    int b[6];
    if (!tr5_frame_bounds(w, p, b))
        return 0;
    return p->y + b[2] <= y && p->y + b[3] >= y - 900 && p->x + b[0] <= x + r && p->x + b[1] >= x - r &&
           p->z + b[4] <= z + r && p->z + b[5] >= z - r;
}
void tr5_spikes_tick(Tr5Motion *w, Tr5Item *i, Tr5Player *p) {
    /* 48bef0. Extension bounces at 5120. Bits 4 and 5 select fixed
       extended and one-shot operation respectively. */
    if (tr5_trigger_active(i) && !i->trap_delay) {
        i->status = 1;
        if (p->health > 0 && spike_contact(w, i, p)) {
            int d = i->trigger & 7;
            if ((i->trap_speed > 1024 || p->gravity) && d > 2 && d < 6) {
                if (p->fall > 6 || i->trap_speed > 1024)
                    p->health = -1;
            } else if (p->speed >= 30) {
                p->health -= 8;
                tr5_random_control(w);
            }
            if (p->health <= 0 && i->pose.y >= p->y) {
                Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
                if (q.valid && q.floor - p->y < 50 && w->na > 149) {
                    tr5_set_animation(w, p, 149);
                    p->state = p->goal = 8;
                    p->gravity = 0;
                }
            }
        }
        i->trap_speed += 128;
        i->trap_age += i->trap_speed;
        if (i->trap_age >= 5120) {
            i->trap_age = 5120;
            if (i->trap_speed > 1024)
                i->trap_speed = (-i->trap_speed) >> 1;
            else {
                i->trap_speed = 0;
                if (!(i->trigger & 16) && p->health > 0)
                    i->trap_delay = 64;
            }
        }
    } else if (tr5_trigger_active(i)) {
        i->trap_speed += 32 + (i->trap_speed >> 3);
        i->trap_age -= i->trap_speed;
        if (i->trap_age < 0) {
            i->trap_speed = 1024;
            i->trap_age = 0;
            i->status = 3;
        }
        if (i->trigger & 32)
            i->trap_delay = 1;
        else if (i->trap_delay)
            i->trap_delay--;
    } else if (!i->timer) {
        i->trap_speed += 32 + (i->trap_speed >> 3);
        if (i->trap_age > 0) {
            i->trap_age -= i->trap_speed;
            if (i->trap_age < 0)
                i->trap_age = 0;
        }
    }
}
