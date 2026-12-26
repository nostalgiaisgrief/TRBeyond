#include "tr5_objects_internal.h"
#include "../ai/tr5_creature.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
void tr5_flip(Tr5Motion *w, int group) {
    if (group < 0 || group >= 256)
        return;
    for (uint32_t j = 0; j < w->nr; j++) {
        Tr5Room *r = &w->rooms[j];
        if (r->alternate < 0 || r->group != group)
            continue;
        int alternate = r->alternate;
        Tr5Room tmp = *r;
        *r = w->rooms[alternate];
        w->rooms[alternate] = tmp;
        r->alternate = alternate;
        w->rooms[alternate].alternate = -1;
        /* PC 418963 swaps the entire room, including the static list read by
           412316. Collision uses the live room while the scene cache keeps
           the authored room and instance for each breakable mesh. */
        for (unsigned k = 0; k < w->nstatic; k++) {
            Tr5Static *s = w->statics + k;
            if (s->room == (int)j)
                s->room = alternate;
            else if (s->room == alternate)
                s->room = (int)j;
        }
    }
    w->objects->flipped[group] ^= 1;
}
static int switch_ready(Tr5Item *i, int timer) {
    if (i->status != 2)
        return i->status != 0 && (i->flags & 0x100) != 0;
    if (i->pose.state == 0 && timer > 0) {
        i->timer = timer == 1 ? 1 : timer * 30;
        i->status = 1;
    } else {
        i->active = 0;
        i->status = 0;
        if (i->one_shot)
            i->flags |= 0x100;
    }
    return 1;
}
/* 47da40/47d7b0. This switch toggles linked objects on the
   penultimate animation frame, skipping intervening flyby parameters. */
unsigned tr5_switch_targets(Tr5Motion *w, Tr5Player *p, unsigned ids[256]) {
    Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
    unsigned at = q.valid ? tr5_floor_data(w, &w->rooms[q.room].sectors[q.sector], p->x, p->z) : 0;
    unsigned count = 0;
    while (at && at < w->nfloor) {
        unsigned h = tr5_word(w, at++), t = h & 31;
        if (t == 4) {
            at += 2;
            for (unsigned n = 0; n < 256 && at < w->nfloor; n++) {
                unsigned a = tr5_word(w, at++), kind = (a >> 10) & 15, id = a & 1023;
                if (kind == 0 && id < w->objects->nitems)
                    ids[count++] = id;
                if ((kind == 1 || kind == 12) && at < w->nfloor)
                    a = tr5_word(w, at++);
                if (a & 0x8000)
                    break;
            }
            break;
        }
        if (h & 0x8000)
            break;
        if (t == 1 || tr5_floor_shape(t) || tr5_ceiling_shape(t))
            at++;
    }
    return count;
}
/* 41a659. Last mesh only, and ordinary shot switches set the target bits rather than toggling them. */
void tr5_shoot_switch(Tr5Motion *w, Tr5Player *lara, Tr5Item *i, int mesh) {
    if (i->flags & 0x40)
        return;
    Tr5Player *p = &i->pose;
    if (i->object == 272)
        i->mesh_bits &= ~(1u << mesh);
    int mask = i->flags & 0x3e00;
    if (mask && mask != 0x3e00) {
        Tr5Query q = tr5_query(w, p->room, p->x, p->y - 256, p->z);
        if (q.valid)
            tr5_trigger_heavy(w, lara, w->rooms[q.room].sectors[q.sector].data, mask);
    } else {
        unsigned ids[256], count = tr5_switch_targets(w, p, ids);
        while (count) {
            Tr5Item *target = w->objects->items + ids[--count];
            target->active = target->status = 1;
            target->flags |= 0x3e00;
        }
    }
    i->active = i->status = 1;
    i->flags |= 0x3e40;
}
void tr5_wall_switch(Tr5Motion *w, Tr5Item *i) {
    Tr5Player *p = &i->pose;
    if (p->animation == w->objects->object_animations[274] + 1 &&
        p->frame == w->animations[p->animation].end - 1) {
        unsigned ids[256], count = tr5_switch_targets(w, p, ids);
        while (count) {
            Tr5Item *j = w->objects->items + ids[--count];
            j->flags ^= 0x3e00;
            if ((j->flags & 0x3e00) == 0x3e00 && j->status != 1)
                j->active = j->status = 1;
        }
    }
    tr5_item_animate(w, i);
}
static void trigger(Tr5Motion *w, Tr5Player *p, unsigned index, int heavy, int heavy_flags) {
    if (!index || index >= w->nfloor)
        return;
    unsigned at = index;
    uint16_t h = 0;
    for (unsigned n = 0; n < 32 && at < w->nfloor; n++) {
        h = tr5_word(w, at++);
        int t = h & 31;
        /* 4168b7: the sequence marker must enable this trigger first. */
        if (t == 20 && !(h & 0x20))
            return;
        if (t == 4)
            break;
        if (t == 1 || tr5_floor_shape(t) || tr5_ceiling_shape(t))
            at++;
        if (h & 0x8000)
            return;
    }
    if ((h & 31) != 4 || at >= w->nfloor)
        return;
    int type = (h >> 8) & 63;
    unsigned setup = tr5_word(w, at++);
    int timer = (int8_t)setup;
    if (heavy) {
        if (type != 5 && type != 10 && type != 11)
            return;
        if (type == 10) {
            if (!heavy_flags)
                return;
            if (heavy_flags < 0)
                setup = (unsigned)((int)(setup | 0x3e00) + heavy_flags);
            else if ((int)(setup & 0x3e00) != heavy_flags)
                return;
        }
    } else if (type == 1 || type == 6) {
        Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
        if (p->y != q.floor)
            return;
    } else if (type == 2) {
        unsigned id = tr5_word(w, at++) & 1023;
        if (id >= w->objects->nitems)
            return;
        Tr5Item *i = &w->objects->items[id];
        if (setup & 0x100)
            i->one_shot = 1;
        if (!switch_ready(i, timer))
            return;
    } else if (type == 4) {
        unsigned id = tr5_word(w, at++) & 1023;
        if (id >= w->objects->nitems || !w->objects->items[id].hidden)
            return;
    } else if (type == 3) {
        unsigned id = tr5_word(w, at++) & 1023;
        if (id >= w->objects->nitems || w->objects->items[id].status != 1 || p->gun_status == 1)
            return;
        w->objects->items[id].status = 2;
    } else if (type != 0 && type != 9)
        return;
    int pending_flip = -1;
    for (unsigned n = 0; n < 256 && at < w->nfloor; n++) {
        unsigned action = tr5_word(w, at++), kind = (action >> 10) & 15, id = action & 1023;
        if (kind == 0 && id < w->objects->nitems) {
            Tr5Item *i = &w->objects->items[id];
            if (!((type == 2 && (i->flags & 0x40)) ||
                  ((type == 6 || type == 9 || type == 11) && (i->flags & 0x80)) ||
                  (type != 2 && type != 6 && type != 9 && type != 11 && (i->flags & 0x100)))) {
                i->timer = timer == 1 ? 1 : timer * 30;
                if (type == 2 || type == 10) {
                    if (heavy_flags >= 0 || ((i->flags ^ setup) & 0x3e00) == 0x3e00) {
                        i->flags ^= setup & 0x3e00;
                        if (setup & 0x100)
                            i->flags |= 0x40;
                    }
                } else if (type == 6 || type == 9 || type == 11) {
                    i->flags &= 0x81ff;
                    if (setup & 0x100)
                        i->flags |= 0x80;
                } else
                    i->flags |= setup & 0x3e00;
                if ((i->flags & 0x3e00) == 0x3e00) {
                    i->flags |= 0x20;
                    if (setup & 0x100)
                        i->flags |= 0x100;
                    if (i->object == TR5_DOG || i->object == TR5_HOUND || tr5_guard_actor(i->object) ||
                        i->object == TR5_SUBMARINE || i->object == TR5_CHEF ||
                        i->object == TR5_SNIPER || tr5_rome_actor(i->object)) {
                        if (!i->active && (i->status == 0 || i->status == 3)) {
                            int force = i->status == 0;
                            if (tr5_creature_enable(w->objects, i, force) || force)
                                i->status = 1;
                            i->active = 1;
                        }
                    } else {
                        i->active = 1;
                        if (i->combat_flags || (tr5_is_pickup(i->object) && (i->trigger & 63) == 5))
                            i->hidden = 0;
                        i->status = 1;
                    }
                }
            }
        }
        /* Root 417094..4171a0; apply only the last requested flip after the list. */
        else if (kind == 7)
            w->objects->finished = 1;
        else if (kind >= 3 && kind <= 5 && id < 256) {
            int *flags = &w->objects->flip_flags[id];
            if (kind == 3) {
                if (!(*flags & 0x100)) {
                    if (type == 2)
                        *flags ^= setup & 0x3e00;
                    else
                        *flags |= setup & 0x3e00;
                    int enabled = (*flags & 0x3e00) == 0x3e00;
                    if (enabled && setup & 0x100)
                        *flags |= 0x100;
                    if (enabled != w->objects->flipped[id])
                        pending_flip = (int)id;
                }
            } else if (kind == 4) {
                *flags |= 0x3e00;
                if (!w->objects->flipped[id])
                    pending_flip = (int)id;
            } else {
                *flags &= ~0x3e00;
                if (w->objects->flipped[id])
                    pending_flip = (int)id;
            }
        } else if (kind == 1 || kind == 12) {
            if (at >= w->nfloor)
                return;
            action = tr5_word(w, at++);
            if (kind == 12 && id < 256 && !w->objects->fly_once[id]) {
                w->objects->fly_request = (type == 6 || type == 9 || type == 11) ? 257 : id + 1;
                if (action & 0x100)
                    w->objects->fly_once[id] = 1;
            }
        } else if (kind == 13 && id == 65) {
            /* 41b288. Return to the submarine at the required depth. */
            if (p && p->y <= 0x3600 && w->objects->inventory[220])
                w->objects->finished = 1;
        } else if (kind == 13 && id < 64 && !(w->objects->played_clips & (UINT64_C(1) << id))) {
            w->objects->cut_request = id;
        } /* terminal bit belongs to the extra camera/flyby word */
        if (action & 0x8000)
            break;
    }
    if (pending_flip >= 0)
        tr5_flip(w, pending_flip);
}
void tr5_trigger(Tr5Motion *w, Tr5Player *p, unsigned index) { trigger(w, p, index, 0, 0); }
void tr5_trigger_heavy(Tr5Motion *w, Tr5Player *p, unsigned index, int flags) {
    trigger(w, p, index, 1, flags);
}
