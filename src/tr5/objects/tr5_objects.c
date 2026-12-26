#include "tr5_objects_internal.h"
#include "../ai/tr5_creature.h"
#include "../ai/tr5_mechanical_head.h"
#include "../player/tr5_combat.h"
#include "../player/tr5_sight.h"
#include "../player/tr5_weapons.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
/* Root PCTomb5.exe: AnimateItem 415300, TriggerActive 4175b0,
   SwitchTrigger 47d670, SwitchControl 47da40, SwitchCollision 47dc70,
   DoorControl 429140, DoorInitialize 43db60, PickupCollision 467c00.
   Only the compared ordinary-door models are enabled in this slice. */
/* Root 4765e8 assigns these even-ID doors the same initializer/control. */
int tr5_is_door(int object) { return (object >= 284 && object <= 310 && !(object & 1)) || object == 326; }
int tr5_is_pickup(int object) { return (object >= 172 && object <= 241) || (object >= 334 && object <= 355); }
/* Campaign root object setup assigns 465590 to these slots. Special trigger
   modes and the level-11 object-430 room update remain separate work. */
static int tr5_is_animator(int object) {
    return object == 118 || object == 161 || (object >= 242 && object <= 257) || object == 272 ||
           object == 273 || (object >= 416 && object <= 447);
}
/* Root AlterFloorHeight 4159f0; AI navigation box flags are not yet simulated. */
static void alter_block_floor(const Tr5Motion *w, Tr5Item *i, int delta) {
    int partial = abs(delta) % 256 != 0;
    if (partial)
        delta += delta < 0 ? -1 : 1;
    Tr5Player *p = &i->pose;
    Tr5Query a = tr5_query(w, p->room, p->x, p->y, p->z);
    Tr5Query b = tr5_query(w, a.room, p->x, p->y + delta - 1024, p->z);
    if (a.room < 0 || a.sector < 0 || b.room < 0 || b.sector < 0)
        return;
    Tr5Sector *floor = &w->rooms[a.room].sectors[a.sector], *above = &w->rooms[b.room].sectors[b.sector];
    int empty = floor->floor == -127;
    floor->floor = (int8_t)((empty ? above->ceiling : floor->floor) + delta / 256);
    if (!empty && floor->floor == above->ceiling && !partial)
        floor->floor = -127;
}
static int block_height(const Tr5Item *i) { return i->trigger == -1 ? 255 : i->trigger == -3 ? 1023 : 1024; }
int tr5_trigger_active(Tr5Item *i) {
    int active = !(i->flags & 0x4000);
    if ((i->flags & 0x3e00) != 0x3e00)
        return !active;
    if (i->timer > 0) {
        if (!--i->timer)
            i->timer = -1;
    } else if (i->timer < -1) {
        if (++i->timer == -1)
            i->timer = 0;
    }
    return i->timer <= -1 ? !active : active;
}
void tr5_item_animate(const Tr5Motion *w, Tr5Item *i) {
    Tr5Player *p = &i->pose;
    const Tr5Animation *a = tr5_advance_frame(w, p);
    if (!a)
        return;
    if (p->frame > a->end) {
        unsigned ci = (uint16_t)a->commands;
        for (int j = 0; j < a->num_commands && ci < w->nc; j++) {
            int c = w->commands[ci++], n = c == 1 ? 3 : c == 2 || c == 5 || c == 6 ? 2 : 0;
            if (ci + (unsigned)n > w->nc)
                return;
            if (c == 1) {
                int x = w->commands[ci], z = w->commands[ci + 2], sn = tr5_sin(w, p->yaw),
                    cs = tr5_cos(w, p->yaw);
                p->x += (x * cs + z * sn) >> 14;
                p->z += (z * cs - x * sn) >> 14;
                p->y += w->commands[ci + 1];
            } else if (c == 2) {
                p->fall = w->commands[ci];
                p->speed = w->commands[ci + 1];
                p->gravity = 1;
            } else if (c == 4)
                i->status = 2;
            ci += (unsigned)n;
        }
        if (a->next < 0 || (uint32_t)a->next >= w->na)
            return;
        p->animation = a->next;
        p->frame = a->next_frame;
        a = &w->animations[p->animation];
        if (p->state != a->state)
            p->state = p->goal = a->state;
    }
    int lateral = 0;
    if (p->gravity) {
        p->fall = (int16_t)(p->fall + (p->fall >= 128 ? 1 : 6));
        p->y += p->fall;
    } else {
        p->speed = (int16_t)tr5_anim_speed(a, p->frame);
        lateral = (int32_t)((uint32_t)a->lateral +
                            (uint32_t)a->lateral_acceleration * (uint32_t)(p->frame - a->base)) >>
                  16;
    }
    p->x += mul_shift(tr5_sin(w, p->yaw), p->speed, 14) + mul_shift(tr5_sin(w, p->yaw + 16384), lateral, 14);
    p->z += mul_shift(tr5_cos(w, p->yaw), p->speed, 14) + mul_shift(tr5_cos(w, p->yaw + 16384), lateral, 14);
}
static void door_open(Tr5Item *i, int open) {
    for (int j = 0; j < 4; j++)
        if (i->door_sector[j]) {
            Tr5Sector *s = i->door_sector[j];
            if (open)
                *s = i->saved[j];
            else {
                s->data = 0;
                s->box |= 0x7ff0;
                s->floor = s->ceiling = -127;
                s->pit = s->sky = 255;
            }
        }
    i->open = open;
}

/* Index the authored floor actions, including inactive alternate rooms.
   A flip changes which floor-data index the query reaches. */
static void index_bridges(Tr5Motion *w) {
    for (unsigned r = 0; r < w->nr; ++r) {
        const Tr5Room *room = &w->rooms[r];
        for (unsigned k = 0; k < (unsigned)room->nx * room->nz; ++k) {
            unsigned data = room->sectors[k].data, at = data;
            while (at && at < w->nfloor) {
                unsigned h = tr5_word(w, at++), type = h & 31;
                if (type == 4) {
                    ++at;
                    while (at < w->nfloor) {
                        unsigned action = tr5_word(w, at++), kind = (action >> 10) & 15, id = action & 1023;
                        if (!kind && id < w->objects->nitems && w->objects->items[id].object == 448)
                            w->objects->platforms[data] = &w->objects->items[id];
                        if (kind == 1 || kind == 12)
                            action = tr5_word(w, at++);
                        if (action & 0x8000)
                            break;
                    }
                    break;
                }
                if (h & 0x8000)
                    break;
                if (type == 1 || tr5_floor_shape(type) || tr5_ceiling_shape(type))
                    ++at;
            }
        }
    }
}

void tr5_objects_free(Tr5Motion *w) {
    if (!w->objects)
        return;
    free(w->objects->platforms);
    free(w->objects->shattered);
    free(w->objects->items);
    free(w->objects->pickup_owner);
    free(w->objects);
    w->objects = NULL;
}
int tr5_objects_init(Tr5Motion *w, const Tr5World *level) {
    w->objects = calloc(1, sizeof *w->objects);
    if (!w->objects)
        return 0;
    if (w->nstatic) {
        w->objects->shattered = calloc(w->nstatic, sizeof *w->objects->shattered);
        if (!w->objects->shattered)
            return 0;
    }
    w->objects->ai_markers = level->ai_markers;
    w->objects->boxes = level->boxes;
    w->objects->overlaps = level->overlaps;
    w->objects->zones = level->zones;
    w->objects->nitems = level->items.count;
    w->objects->items = calloc(w->objects->nitems, sizeof *w->objects->items);
    w->objects->pickup_owner = calloc(w->objects->nitems, sizeof *w->objects->pickup_owner);
    if (!w->objects->items || !w->objects->pickup_owner)
        return 0;
    for (unsigned j = 0; j < TR5_OBJECT_COUNT; j++)
        w->objects->object_animations[j] = -1;
    for (unsigned j = 0; j < level->models.count; j++) {
        const uint8_t *src = level->models.data + 20 * j;
        uint32_t id;
        int16_t animation;
        memcpy(&id, src, 4);
        memcpy(&animation, src + 16, 2);
        if (id < TR5_OBJECT_COUNT) {
            tr5_combat_model(w->objects, level, id, src);
            w->objects->object_animations[id] = animation;
            w->objects->loaded[id] = src[4] || src[5];
        }
    }
    /* PC 473cd0: the sailor supplies meshes but borrows the guard animation set. */
    if (w->objects->loaded[TR5_CREWMAN]) {
        int source = w->objects->loaded[33] ? 33 : TR5_GUARD;
        if (w->objects->loaded[source])
            w->objects->object_animations[TR5_CREWMAN] = w->objects->object_animations[source];
    }
    for (unsigned j = 0; j < w->objects->nitems; j++) {
        Tr5Item *i = w->objects->items + j;
        const uint8_t *src = level->items.data + 24 * j;
        int16_t id, trigger;
        uint16_t flags;
        memcpy(&id, src, 2);
        memcpy(&i->pose.room, src + 2, 2);
        memcpy(&i->pose.x, src + 4, 12);
        memcpy(&i->pose.yaw, src + 16, 2);
        memcpy(&trigger, src + 20, 2);
        memcpy(&flags, src + 22, 2);
        if (id < 0 || id >= TR5_OBJECT_COUNT || (unsigned)i->pose.room >= w->nr)
            return 0;
        i->object = id;
        i->flags = flags;
        i->trigger = trigger;
        if (id == 282) {
            i->turns = trigger;
            i->trigger = abs(trigger);
        }
        i->mesh_bits = (id == 341 || id == 345 || id == 346 || id == 347) ? 1u : id == 283 ? 3u : UINT32_MAX;
        int anim = w->objects->object_animations[id];
        if ((unsigned)anim >= w->na) {
            i->hidden = 1;
            continue;
        }
        i->pose.move_angle = i->pose.yaw;
        tr5_set_animation(w, &i->pose, anim);
        i->collidable = 1;
        tr5_combat_item(i);
        i->swap_mesh = id == 164; /* 43edb0 */
        if (tr5_is_pickup(i->object) &&
            ((i->trigger & 63) == 0 || (i->trigger & 63) == 3 || (i->trigger & 63) == 4))
            i->pose.y -= tr5_frame_bound(w, &i->pose, 3);
        /* PC 43e2b0 stores the mesh-adjusted landing height before hiding the pickup. */
        if (tr5_is_pickup(i->object) && (i->trigger & 63) == 5) {
            i->pickup_landing_y = (int16_t)(i->pose.y - tr5_frame_bound(w, &i->pose, 3));
            i->hidden = 1;
            i->status = 3;
        }
        if (i->flags & 0x100) {
            i->hidden = 1;
            i->status = 3;
            i->flags -= 0x100;
        }
        if ((i->flags & 0x3e00) == 0x3e00) {
            i->flags = (i->flags - 0x3e00) | 0x4020;
            i->active = 1;
            i->status = 1;
        }
        /* PC 43f000 seeds the two banks of four meshes out of phase. */
        if (i->object == 152) {
            i->trap_age = (i->trigger & 3) * 64;
            i->trap_delay = (int16_t)i->trigger;
            i->mesh_bits = 0x22u << (i->trigger & 31);
        }
        if (i->object == TR5_SUBMARINE) {
            tr5_creature_animation(w, i, 0, 0);
            i->max_turn = 182;
            i->pose.goal = 0;
            if (!i->trigger)
                i->trigger = 120;
        }
        /* PC 410990 places the cook at his work surface. */
        if (i->object == TR5_CHEF) {
            i->pose.x += mul_shift(tr5_sin(w, i->pose.yaw), 768, 14);
            i->pose.z += mul_shift(tr5_cos(w, i->pose.yaw), 768, 14);
            i->pose.state = i->pose.goal = 1;
        } else if (tr5_guard_actor(i->object) || i->object == TR5_SNIPER)
            tr5_guard_start(w, i);
        else if (i->object == TR5_DOG || i->object == TR5_HOUND)
            tr5_dog_start(w, i);
        else if (tr5_rome_actor(i->object))
            tr5_rome_start(w, i);
        if (i->object == 134 && i->trigger < 0) {
            i->flags |= 0x3e20;
            i->active = 1;
            i->status = 1;
        }
    }
    for (unsigned j = 0; j < w->objects->nitems; j++)
        w->objects->pickup_owner[j] = -1;
    for (unsigned j = 0; j < w->objects->nitems; j++)
        if (tr5_searchable(w->objects->items[j].object) || tr5_guard_actor(w->objects->items[j].object)) {
            const Tr5Player *owner = &w->objects->items[j].pose;
            for (unsigned k = 0; k < w->objects->nitems; k++) {
                const Tr5Item *item = &w->objects->items[k];
                const Tr5Player *q = &item->pose;
                if (w->objects->pickup_owner[k] < 0 && tr5_is_pickup(item->object) &&
                    q->room == owner->room && abs(q->x - owner->x) < 512 && abs(q->z - owner->z) < 512 &&
                    abs(q->y - owner->y) < 256)
                    w->objects->pickup_owner[k] = (int)j;
            }
        }
    for (unsigned j = 0; j < w->objects->nitems; j++) {
        Tr5Item *i = w->objects->items + j;
        if (i->object == 142 && i->collidable)
            tr5_crane_init(w, i);
        if (i->object == 65 && i->collidable)
            tr5_head_init(w->objects, i);
        if ((i->object == 105 || i->object == 448) && !w->objects->platforms) {
            w->objects->platforms = calloc(w->nfloor, sizeof *w->objects->platforms);
            if (!w->objects->platforms)
                return 0;
        }
        if (i->collidable)
            tr5_trap_start(w, i);
    }
    if (w->objects->platforms)
        index_bridges(w);
    /* Save both portal faces before shutting any door; do not lose shared data. */
    for (uint32_t j = 0; j < w->objects->nitems; j++) {
        Tr5Item *i = &w->objects->items[j];
        if (!tr5_is_door(i->object) || i->trigger == 1)
            continue;
        Tr5Player *q = &i->pose;
        int dx = q->yaw == 16384    ? -1024
                 : q->yaw == -16384 ? 1024
                                    : 0,
            dz = q->yaw == 0        ? -1024
                 : q->yaw == -32768 ? 1024
                                    : 0,
            idx;
        Tr5Sector *a = tr5_sector_at(w, q->room, q->x + dx, q->z + dz, 0, &idx);
        if (!a)
            continue;
        i->door_sector[0] = a;
        i->saved[0] = *a;
        int alt = w->rooms[q->room].alternate;
        if (alt >= 0) {
            Tr5Sector *b = tr5_sector_at(w, alt, q->x + dx, q->z + dz, 0, &idx);
            if (b) {
                i->door_sector[2] = b;
                i->saved[2] = *b;
            }
        }
        int dest = tr5_door(w, a);
        if (dest != 255 && (unsigned)dest < w->nr) {
            Tr5Sector *b = tr5_sector_at(w, dest, q->x, q->z, 0, &idx);
            if (b) {
                i->door_sector[1] = b;
                i->saved[1] = *b;
            }
            alt = w->rooms[dest].alternate;
            if (alt >= 0) {
                b = tr5_sector_at(w, alt, q->x, q->z, 0, &idx);
                if (b) {
                    i->door_sector[3] = b;
                    i->saved[3] = *b;
                }
            }
        }
    }
    for (uint32_t j = 0; j < w->objects->nitems; j++)
        if (tr5_is_door(w->objects->items[j].object))
            door_open(&w->objects->items[j], 0);
    return 1;
}
void tr5_item_control(Tr5Motion *w, Tr5Item *i) {
    if (!i->active)
        return;
    /* 4421c0 changes both banks on the same eight-bit counter wrap. */
    if (i->object == 152) {
        if (tr5_trigger_active(i) && i->trigger != -1) {
            i->trap_age = (i->trap_age + 1) & 255;
            if (!i->trap_age) {
                i->trap_delay = (i->trap_delay + 1) & 3;
                i->mesh_bits = 0x22u << i->trap_delay;
            }
        }
        return;
    }
    /* Root RaisingBlockControl 48c3d0, object 134 (first-level blocks).
       Sound 148, camera bounce and AI boxes remain outside this controller slice. */
    if (tr5_is_pickup(i->object) && (i->trigger & 63) == 5) {
        /* PC 467a00 queries the room before clamping the landing. */
        Tr5Player *p = &i->pose;
        p->fall += 6;
        p->y += p->fall;
        Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
        if (q.valid)
            p->room = q.room;
        if (p->y > i->pickup_landing_y) {
            p->y = i->pickup_landing_y;
            if (p->fall > 64)
                p->fall = (-p->fall) >> 2;
            else
                i->trigger &= ~63;
        }
    } else if (tr5_is_pickup(i->object) && (i->trigger & 63) == 9)
        tr5_item_animate(w, i); /* PC 467a8b */
    else if (i->object == 394)
        tr5_marker_tick(w, i);
    else if (i->object == 389)
        tr5_winch_tick(w, i);
    else if (i->object == 395)
        tr5_pedestal_tick(w, i);
    else if (i->object == 274 && i->trigger >= 8)
        tr5_wall_switch(w, i);
    else if (i->object == 105 || i->object == 106 || i->object == 109 || i->object == 111) {
        tr5_floor_trap_tick(w, i);
    } else if (i->object == 156 && i->trigger != 0 && i->trigger != 111 && i->trigger != 222 &&
               i->trigger != 333) {
        if (tr5_trigger_active(i)) {
            Tr5Player *p = &i->pose;
            Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
            if (q.valid)
                tr5_trigger_heavy(w, p, w->rooms[q.room].sectors[q.sector].data, 0);
            i->active = 0;
        }
    } else if (i->object == 134) {
        if (tr5_trigger_active(i)) {
            if (!i->block_floor) {
                alter_block_floor(w, i, -block_height(i));
                i->block_floor = 1;
            }
            if (i->trigger < 0)
                i->block_progress = 1;
            else if (i->block_progress < 4096)
                i->block_progress += 64;
        } else if (i->block_progress > 0 && i->trigger >= 0)
            i->block_progress -= 64;
        else if (i->block_floor) {
            i->block_progress = 0;
            alter_block_floor(w, i, block_height(i));
            i->block_floor = 0;
        }
    } else if ((i->object >= 266 && i->object <= 271) || i->object == 282) {
        i->flags |= 0x3e00;
        if (!tr5_trigger_active(i) && !(i->flags & 0x100)) {
            i->pose.goal = 1;
            i->timer = 0;
        }
        tr5_item_animate(w, i);
    } else if (i->object == 122 && i->trigger < 0) { /* Root 48a4b4; controller phase stores item_flags[0]. */
        if (tr5_trigger_active(i)) {
            if (!i->block_progress) {
                if (i->trigger < -100)
                    i->trigger += 100;
                i->block_progress = 1;
            } else if (i->block_progress == 1) {
                int group = -i->trigger;
                if (group >= 0 && group < 256) {
                    tr5_flip(w, group);
                    w->objects->flip_flags[group] ^= 0x3e00;
                }
                i->block_progress = 2;
            }
        }
    } else if (i->object == 283) { /* Root 47fc80. Cover debris and sound are separate effects. */
        if (i->mesh_bits & 2) {
            i->mesh_bits = 5;
            i->active = 0;
        } else {
            if (i->pose.state == 0)
                i->pose.goal = 1;
            tr5_item_animate(w, i);
            if (i->pose.state == 0)
                i->pose.yaw = (int16_t)(i->pose.yaw + 16384);
        }
    } else if (tr5_is_animator(i->object) &&
               (i->trigger == 0 || (i->object == 439 && w->objects->head.owner))) {
        if (tr5_trigger_active(i)) {
            i->status = 1;
            tr5_item_animate(w, i);
            if (i->object == 273 && i->pose.frame >= w->animations[i->pose.animation].end) {
                i->pose.frame = w->animations[i->pose.animation].base;
                i->active = 0;
                i->status = 0;
                i->flags &= ~0x3e00;
            }
        }
    } else if (i->object == 326) {
        if (!i->open)
            door_open(i, 1);
        tr5_item_animate(w, i);
    } /* Root 429840 */
    else if (tr5_is_door(i->object) && i->trigger != 1) {
        if (tr5_trigger_active(i)) {
            if (i->pose.state == 0)
                i->pose.goal = 1;
            else if (!i->open)
                door_open(i, 1);
        } else {
            if (i->pose.state == 1)
                i->pose.goal = 0;
            else if (i->open)
                door_open(i, 0);
        }
        tr5_item_animate(w, i);
    }
}

/* 44ba80: a turn counts at frame 44 of the winding loop.
   The switch object's own animation loops independently. */
static void winding_tick(Tr5Motion *w, Tr5Player *p, unsigned input) {
    if (p->state != 104 || (unsigned)p->interaction >= w->objects->nitems)
        return;
    Tr5Item *i = w->objects->items + p->interaction;
    if (i->object != 282)
        return;
    p->goal = (input & TR5_ACTION) && i->trigger ? 104 : 2;
    if (p->animation == 340 && p->frame == w->animations[340].base + 44 && i->trigger) {
        if (!--i->trigger) {
            if (!i->switch_locked)
                i->status = 2;
            i->switch_used = 1;
            if (i->turns < 0)
                i->one_shot = 1;
            else
                i->trigger = i->turns;
        } else if (i->switch_used) {
            i->switch_used = 0;
            i->status = 2;
        }
    }
    if (p->animation == 341 && p->frame == w->animations[341].end - 1)
        p->gun_status = 0;
}
/* PC 485885..485948. A flyby can activate this destination with a
   heavy trigger. 512 and 666 are unrelated special controllers. */
static void teleport_tick(Tr5Motion *w, Tr5Item *i, Tr5Player *p) {
    if (!i->active || i->trigger == 512 || i->trigger == 666 || !tr5_trigger_active(i))
        return;
    const Tr5Player *target = &i->pose;
    Tr5Query q = tr5_query(w, target->room, target->x, target->y, target->z);
    if (!q.valid)
        return;
    p->x = target->x;
    p->z = target->z;
    p->y = q.floor;
    p->room = (int16_t)q.room;
    p->yaw = (int16_t)(target->yaw + 32768);
    i->active = 0;
    if (i->flags & 0x100) {
        i->hidden = 1;
        i->collidable = 0;
        i->flags |= 0x8000;
    } else
        i->flags &= ~0x3e00;
}

void tr5_objects_tick(Tr5Motion *w, Tr5Player *p, unsigned input) {
    p->nsounds = 0;
    if (p->suit.active)
        tr5_dive_tick(w, p, input);
    if (p->gun_status == 1 && p->state == 2 && p->goal == 2 && p->animation == 103 && !p->gravity)
        p->gun_status = 0;
    for (unsigned j = 0; j < w->objects->nitems; j++) {
        Tr5Item *item = w->objects->items + j;
        if (!item->collidable)
            continue;
        if (item == w->objects->crane.load)
            tr5_crane_tick(w, p);
        else if (item->object == 387)
            teleport_tick(w, item, p);
        else if (item->object == 117 && item->active)
            tr5_spikes_tick(w, item, p);
        else if (item->object == 65)
            tr5_head_tick(w, item, p);
        else if (item->object == TR5_SUBMARINE)
            tr5_submarine_tick(w, item, p);
        else if (item->object == TR5_CHEF)
            tr5_chef_tick(w, item, p);
        else if (item->object == TR5_DOG || item->object == TR5_HOUND)
            tr5_dog_tick(w, item, p);
        else if (tr5_rome_actor(item->object))
            tr5_rome_tick(w, item, p);
        else if (item->object == TR5_SNIPER ||
                 (tr5_guard_actor(item->object) &&
                  (item->trigger == 0 || item->trigger == 3 || item->pose.health <= 0)))
            tr5_guard_tick(w, item, p);
        else if (item->combat_flags) {
            if (item->active && !item->hidden && item->pose.health > 0)
                tr5_creature_enable(w->objects, item, 0);
            else
                tr5_creature_release(w->objects, item);
        } else if (item->object == 129 || item->object == 130)
            tr5_fan_tick(w, item, p);
        else if (tr5_searchable(item->object))
            tr5_search_control(w, p, item);
        else
            tr5_item_control(w, item);
    }
    tr5_effects_tick(w, p);
    input = tr5_sight_input(w, p, input);
    winding_tick(w, p, input);
    tr5_tightrope_control(w, p, input);
    if (p->moving && p->water_status != 1) {
        int x = p->x, y = p->y, z = p->z;
        tr5_animate(w, p);
        p->x = x;
        p->y = y;
        p->z = z;
        p->ticks++;
    } else
        tr5_tick(w, p, input);
    if (!p->water_status || p->water_status == 1)
        tr5_interact(w, p, input);
    tr5_crane_contact(w, p);
    Tr5Item lara = {.pose = *p};
    for (int k = 0; k < 5; k++) {
        int id = w->objects->slots[k] - 1;
        if (id < 0)
            continue;
        Tr5Item *item = &w->objects->items[id];
        if ((item->object == TR5_DOG || item->object == TR5_HOUND || item->object == TR5_CHEF ||
             tr5_rome_actor(item->object)) &&
            item->pose.health > 0 && abs(item->pose.x - p->x) < 2048 && abs(item->pose.z - p->z) < 2048)
            item->touch = tr5_item_touch(w, item, &lara, NULL);
    }
    if (w->objects->sight.zoom)
        tr5_sight_tick(w, p);
    else
        tr5_weapon_tick(w, p, input);
    Tr5Query q = tr5_query(w, p->room, p->x, p->y - 381, p->z);
    if (q.valid)
        tr5_trigger(w, p, tr5_floor_data(w, &w->rooms[q.room].sectors[q.sector], p->x, p->z));
    if (w->objects->cut_request == 2)
        tr5_chef_action(w, p, input);
    tr5_shattered_triggers(w, p);
}
