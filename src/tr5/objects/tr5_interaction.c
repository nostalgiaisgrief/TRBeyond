#include "tr5_inventory.h"
#include "../player/tr5_combat.h"
#include "tr5_objects_internal.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
/* PC 469660, tables 509c34/509c3c/509c44. Lockers and chests use the same carried chain. */
void tr5_search_control(Tr5Motion *w, Tr5Player *p, Tr5Item *item) {
    if (!tr5_searchable(item->object) || !item->active)
        return;
    tr5_item_animate(w, item);
    int frame = item->pose.frame - w->animations[item->pose.animation].base;
    if (item->object == 164)
        item->swap_mesh = frame <= 0;
    if (frame == (item->object == 164 ? 180 : item->object == 166 ? 100 : 153)) {
        int owner = (int)(item - w->objects->items);
        for (unsigned j = 0; j < w->objects->nitems; j++)
            if (w->objects->pickup_owner[j] == owner && !w->objects->items[j].hidden) {
                tr5_inventory_add(w, p, w->objects->items[j].object);
                w->objects->items[j].hidden = 1;
                w->objects->items[j].status = 3;
                w->objects->items[j].active = 0;
            }
    }
    if (item->status == 2) {
        item->active = 0;
        item->status = 0;
    }
}
static int target_angle(const Tr5Motion *w, int x, int z) { return (uint16_t)-tr5_angle(w, x, z); }
static void move_position(Tr5Player *p, int x, int y, int targetz) {
    int dx = x - p->x, dy = y - p->y, dz = targetz - p->z;
    int d = (int)sqrt((double)dx * dx + (double)dy * dy + (double)dz * dz);
    if (d <= 12) {
        p->x = x;
        p->y = y;
        p->z = targetz;
    } else {
        int scale = (12 << 16) / d;
        p->x += mul_shift(dx, scale, 16);
        p->y += mul_shift(dy, scale, 16);
        p->z += mul_shift(dz, scale, 16);
    }
}
/* 467cc5..467e0e. Ordinary submerged pickups share Lara's yaw,
   with a fixed downward pitch. Bounds and offset: 509bb4 / 509bd0. */
static void underwater_pickup(Tr5Motion *w, Tr5Player *p, Tr5Item *i, int id, unsigned input) {
    if (p->interaction == id && p->state == 39 && p->animation == 130 &&
        p->frame == w->animations[130].base + 18) {
        tr5_inventory_add(w, p, i->object);
        i->hidden = 1;
        i->active = 0;
        i->status = 3;
        if (i->trigger & 0xc0)
            i->flags |= 0x20;
        return;
    }
    int moving = p->moving && p->interaction == id;
    if (!moving && (!(input & TR5_ACTION) || p->gun_status || p->state != 13))
        return;
    int dx = p->x - i->pose.x, dy = p->y - i->pose.y, dz = p->z - i->pose.z;
    int sn = tr5_sin(w, p->yaw), cs = tr5_cos(w, p->yaw);
    int sp = tr5_sin(w, -4550), cp = tr5_cos(w, -4550);
    int lateral = (dx * cs - dz * sn) >> 14;
    int forward = (dx * sn + dz * cs) >> 14;
    if (abs(lateral) > 512 || abs((dy * cp + forward * sp) >> 14) > 512 ||
        abs((forward * cp - dy * sp) >> 14) > 512 || abs(p->pitch + 4550) > 8190 || abs(p->roll) > 8190) {
        if (moving)
            p->moving = p->gun_status = 0;
        return;
    }
    int z = (-200 * sp - 350 * cp) >> 14;
    int x = i->pose.x + mul_shift(sn, z, 14), y = i->pose.y + ((-200 * cp + 350 * sp) >> 14);
    int targetz = i->pose.z + mul_shift(cs, z, 14);
    p->interaction = id;
    move_position(p, x, y, targetz);
    p->pitch += clamp(-4550 - p->pitch, -364, 364);
    p->roll += clamp(-p->roll, -364, 364);
    p->moving = 1;
    if (p->x == x && p->y == y && p->z == targetz && p->pitch == -4550 && !p->roll) {
        tr5_animation_only(w, p, 130);
        p->state = 39;
        p->goal = 13;
        p->moving = 0;
        p->gun_status = 1;
    }
}
static int move_to_item(const Tr5Motion *w, Tr5Player *p, const Tr5Player *item, int z) {
    int x = item->x + mul_shift(tr5_sin(w, item->yaw), z, 14), y = p->y,
        targetz = item->z + mul_shift(tr5_cos(w, item->yaw), z, 14);
    move_position(p, x, y, targetz);
    int delta = (int16_t)(item->yaw - p->yaw);
    p->yaw = (int16_t)(p->yaw + clamp(delta, -364, 364));
    p->roll = (int16_t)(p->roll + clamp(-p->roll, -364, 364));
    if (!p->moving) {
        int quad = (((target_angle(w, p->x - x, p->z - targetz) + 8192) >> 14) -
                    ((uint16_t)(item->yaw + 8192) >> 14)) &
                   3;
        const int anims[] = {65, 1, 67, 40};
        tr5_set_animation(w, p, anims[quad]);
        p->moving = 1;
        p->gun_status = 1;
    }
    return p->x == x && p->z == targetz && p->yaw == item->yaw && !p->roll;
}
/* DoorCollision 429550, bounds 50783c and alignment 507800. */
static void interact_pry_door(Tr5Motion *w, Tr5Player *p, Tr5Item *i, int id, unsigned input) {
    int moving = p->moving && p->interaction == id;
    if (i->status == 1 || (!moving && (!((input & TR5_ACTION) || p->selected_inventory == 240) ||
                                       p->state != 2 || p->animation != 103 || p->gravity || p->gun_status)))
        return;
    Tr5Player target = i->pose;
    target.yaw = (int16_t)(target.yaw + 32768);
    int dx = p->x - target.x, dz = p->z - target.z, dy = p->y - target.y;
    if (abs(dx) > 1024 || abs(dz) > 1024)
        return;
    int sn = tr5_sin(w, target.yaw), cs = tr5_cos(w, target.yaw);
    int x = (dx * cs - dz * sn) >> 14, z = (dx * sn + dz * cs) >> 14;
    if (abs(x) > 512 || z < 0 || z > 512 || dy < -1024 || dy > 0 ||
        abs((int16_t)(p->yaw - target.yaw)) > 14560 || abs(p->pitch) > 14560 || abs(p->roll) > 14560) {
        if (moving)
            p->moving = p->gun_status = 0;
        return;
    }
    if (!moving && p->selected_inventory != 240) {
        if (p->selected_inventory < 0 && w->objects->inventory[240])
            p->inventory_request = 240;
        return;
    }
    p->selected_inventory = -1;
    p->interaction = id;
    target.x += mul_shift(cs, -412, 14);
    target.z += mul_shift(sn, 412, 14);
    if (!move_to_item(w, p, &target, 256))
        return;
    int goal = p->goal;
    tr5_set_animation(w, p, 403);
    p->state = 89;
    p->goal = (int16_t)goal;
    p->moving = 0;
    p->gun_status = 1;
    i->active = i->status = i->pose.goal = 1;
    i->flags |= 0x3e00;
}

/* Kick door collision 429b30; original bounds 50780c, offset 5077b0. */
static void interact_kick_door(Tr5Motion *w, Tr5Player *p, Tr5Item *i, int id, unsigned input) {
    int moving = p->moving && p->interaction == id;
    if (!moving && !((input & TR5_ACTION) && p->state == 2 && p->animation == 103 && i->status != 1 &&
                     !p->gravity && !p->gun_status))
        return;
    Tr5Player target = i->pose;
    target.yaw = (int16_t)(target.yaw + 32768);
    int dx = p->x - target.x, dz = p->z - target.z;
    if (abs(dx) > 2048 || abs(dz) > 2048)
        return;
    int x = (dx * tr5_cos(w, target.yaw) - dz * tr5_sin(w, target.yaw)) >> 14,
        z = (dx * tr5_sin(w, target.yaw) + dz * tr5_cos(w, target.yaw)) >> 14;
    if (abs(x) > 384 || z < -1024 || z > 512 || p->y != target.y ||
        abs((int16_t)(p->yaw - target.yaw)) > 5460 || abs(p->pitch) > 1820 || abs(p->roll) > 1820) {
        if (moving) {
            p->moving = 0;
            p->gun_status = 0;
        }
        return;
    }
    if (move_to_item(w, p, &target, 220)) {
        int goal = p->goal;
        tr5_set_animation(w, p, 412);
        p->state = 117;
        p->goal = (int16_t)goal;
        i->active = 1;
        i->status = 1;
        i->flags |= 0x20;
        p->moving = 0;
        p->gun_status = 1;
        p->head_yaw = p->head_pitch = p->torso_yaw = p->torso_pitch = 0;
    } else
        p->interaction = id;
}
/* Root 47fd20, bounds 509f94 and alignment offset 509fc0. The temporary
   orientation follows Lara; the statue retains its authored orientation. */
static void interact_rotating_switch(Tr5Motion *w, Tr5Player *p, Tr5Item *i, int id, unsigned input) {
    if ((i->flags & 0x100) || !(i->mesh_bits & 4))
        return;
    int moving = p->moving && p->interaction == id;
    if (!moving &&
        !((input & TR5_ACTION) && !p->gun_status && p->state == 2 && p->animation == 103 && !p->gravity))
        return;
    Tr5Player target = i->pose;
    target.yaw = p->yaw;
    int dx = p->x - target.x, dz = p->z - target.z;
    int x = (int32_t)((uint32_t)dx * (uint32_t)tr5_cos(w, target.yaw) -
                      (uint32_t)dz * (uint32_t)tr5_sin(w, target.yaw)) >>
            14;
    int z = (int32_t)((uint32_t)dx * (uint32_t)tr5_sin(w, target.yaw) +
                      (uint32_t)dz * (uint32_t)tr5_cos(w, target.yaw)) >>
            14;
    if (abs(x) > 256 || abs(z) > 512 || p->y != target.y || abs(p->pitch) > 1820 || abs(p->roll) > 1820) {
        if (moving) {
            p->moving = 0;
            p->gun_status = 0;
        }
        return;
    }
    if (move_to_item(w, p, &target, -400)) {
        int goal = p->goal;
        tr5_set_animation(w, p, 460);
        p->state = 126;
        p->goal = (int16_t)goal;
        i->active = 1;
        i->status = 1;
        i->flags |= 0x20;
        p->moving = 0;
        p->gun_status = 1;
        p->head_yaw = p->head_pitch = p->torso_yaw = p->torso_pitch = 0;
    }
    p->interaction = id;
}
/* PC 4699a0 narrows locker bounds by 64 on each side. */
static void interact_search(Tr5Motion *w, Tr5Player *p, Tr5Item *i, int id, unsigned input) {
    int moving = p->moving && p->interaction == id;
    if (!moving &&
        !((input & TR5_ACTION) && !p->gun_status && p->state == 2 && p->animation == 103 && i->status == 0))
        return;
    const Tr5Player *target = &i->pose;
    int dx = p->x - target->x, dz = p->z - target->z;
    int x = (int32_t)((uint32_t)dx * (uint32_t)tr5_cos(w, target->yaw) -
                      (uint32_t)dz * (uint32_t)tr5_sin(w, target->yaw)) >>
            14;
    int z = (int32_t)((uint32_t)dx * (uint32_t)tr5_sin(w, target->yaw) +
                      (uint32_t)dz * (uint32_t)tr5_cos(w, target->yaw)) >>
            14;
    int front = tr5_frame_bound(w, target, 4);
    int margin = i->object == 164 ? -64 : 128;
    if (x < tr5_frame_bound(w, target, 0) - margin || x > tr5_frame_bound(w, target, 1) + margin ||
        z < front - 200 || z > tr5_frame_bound(w, target, 5) + 200 || p->y != target->y ||
        abs((int16_t)(p->yaw - target->yaw)) > 5460 || abs(p->pitch) > 1820 || abs(p->roll) > 1820) {
        if (moving) {
            p->moving = 0;
            p->gun_status = 0;
        }
        return;
    }
    if (move_to_item(w, p, target, front - (i->object == 166 ? 96 : 160))) {
        int goal = p->goal;
        tr5_set_animation(w, p, i->object == 164 ? 464 : i->object == 166 ? 465 : 466);
        p->state = 89;
        p->goal = (int16_t)goal;
        p->moving = 0;
        p->gun_status = 1;
        p->head_yaw = p->head_pitch = p->torso_yaw = p->torso_pitch = 0;
        i->active = 1;
        i->status = 1;
        i->flags |= 0x20;
        tr5_animation_only(w, &i->pose, w->objects->object_animations[i->object] + 1);
        tr5_item_animate(w, i);
    } else
        p->interaction = id;
}
/* PC 468930. Slot 265 reads a reusable card. Only trigger 1 times the mesh change. */
static void interact_key(Tr5Motion *w, Tr5Player *p, Tr5Item *i, int id, unsigned input) {
    int moving = p->moving && p->interaction == id;
    if (!moving && !(((input & TR5_ACTION) || p->selected_inventory >= 0) && p->state == 2 &&
                     p->animation == 103 && !p->gun_status))
        return;
    int dx = p->x - i->pose.x, dz = p->z - i->pose.z;
    if (abs(dx) > 1024 || abs(dz) > 1024)
        return;
    int x = (dx * tr5_cos(w, i->pose.yaw) - dz * tr5_sin(w, i->pose.yaw)) >> 14,
        z = (dx * tr5_sin(w, i->pose.yaw) + dz * tr5_cos(w, i->pose.yaw)) >> 14;
    int angle = (int16_t)(p->yaw - i->pose.yaw);
    if (abs(x) > 256 || z < 0 || z > 412 || p->y != i->pose.y || abs(angle) > 5460 || abs(p->roll) > 1820) {
        if (moving) {
            p->moving = 0;
            p->gun_status = 0;
        }
        return;
    }
    int card = i->object == 265;
    int object = 196 + i->object - 258;
    if (!moving) {
        if (i->status)
            return;
        if (p->selected_inventory < 0) {
            if (w->objects->inventory[object] > 0)
                p->inventory_request = object;
            return;
        }
        if (p->selected_inventory != object)
            return;
    }
    p->interaction = id;
    if (move_to_item(w, p, &i->pose, 312)) {
        if (!card && w->objects->inventory[object] > 0)
            w->objects->inventory[object]--;
        if (card && i->trigger == 1)
            i->timer = 92;
        int goal = p->goal;
        tr5_set_animation(w, p, card ? 437 : 131);
        p->state = 42;
        p->goal = (int16_t)goal;
        p->moving = 0;
        p->gun_status = 1;
        p->head_yaw = p->head_pitch = p->torso_yaw = p->torso_pitch = 0;
        i->status = 1;
        i->flags |= 0x20;
    }
    p->selected_inventory = -1;
}
/* Ordinary puzzle receptacles only (468c70 / 4693a0), no special trigger modes. */
static int puzzle_has_trigger(const Tr5Motion *w, const Tr5Item *i, int id) {
    Tr5Query q = tr5_query(w, i->pose.room, i->pose.x, i->pose.y, i->pose.z);
    if (!q.valid || q.sector < 0)
        return 0;
    unsigned at = tr5_floor_data(w, &w->rooms[q.room].sectors[q.sector], i->pose.x, i->pose.z);
    if (!at)
        return 0;
    for (unsigned n = 0; n < 32 && at < w->nfloor; n++) {
        unsigned h = tr5_word(w, at++);
        if ((h & 31) == 4) {
            at++;
            break;
        }
        if (h & 0x8000)
            return 0;
        if ((h & 31) == 1 || tr5_floor_shape(h & 31) || tr5_ceiling_shape(h & 31))
            at++;
    }
    for (unsigned n = 0; n < 256 && at < w->nfloor; n++) {
        unsigned a = tr5_word(w, at++);
        if (!(a & 0x3c00) && (a & 1023) == (unsigned)id)
            return 1;
        if (a & 0x8000)
            break;
    }
    return 0;
}
static void interact_puzzle(Tr5Motion *w, Tr5Player *p, Tr5Item *i, int id, unsigned input) {
    int departure = w->objects->script.file_id == 5 && i->trigger == 1029;
    if (!departure && i->trigger != 0 && i->trigger != 998 && i->trigger != 999)
        return;
    if (p->interaction == id && p->state == 43 && p->frame == w->animations[134].base + 80 && i->one_shot) {
        int replacement = i->object + 8, animation = w->objects->object_animations[replacement];
        if (animation < 0)
            return;
        i->object = replacement;
        tr5_set_animation(w, &i->pose, animation);
        i->flags |= 0x3e00;
        i->active = 1;
        i->status = 1;
        /* PC 4694cb. The socket parameter encodes the cutscene number. */
        if (departure)
            w->objects->cut_request = i->trigger - 1024;
        /* PC 469444. A filled socket can expose a co-located wall switch. */
        if (i->trigger == 998) {
            for (uint32_t j = 0; j < w->objects->nitems; ++j) {
                Tr5Item *sw = &w->objects->items[j];
                if (sw->object != 274 || sw->pose.x != i->pose.x || sw->pose.z != i->pose.z ||
                    sw->trigger < 7 || sw->trigger >= 256)
                    continue;
                tr5_flip(w, sw->trigger - 7);
                w->objects->flip_flags[sw->trigger] ^= 0x3e00;
                sw->hidden = sw->status = 0;
                sw->flags |= 0x20;
            }
        }
        i->one_shot = 0;
        return;
    }
    int moving = p->moving && p->interaction == id;
    if (!moving && !(((input & TR5_ACTION) || p->selected_inventory >= 0) && p->state == 2 &&
                     p->animation == 103 && !p->gun_status))
        return;
    if (!moving && !puzzle_has_trigger(w, i, id))
        return;
    int dx = p->x - i->pose.x, dz = p->z - i->pose.z;
    if (abs(dx) > 2048 || abs(dz) > 2048)
        return;
    int x = (dx * tr5_cos(w, i->pose.yaw) - dz * tr5_sin(w, i->pose.yaw)) >> 14,
        z = (dx * tr5_sin(w, i->pose.yaw) + dz * tr5_cos(w, i->pose.yaw)) >> 14;
    int angle = (int16_t)(p->yaw - i->pose.yaw);
    if (x < tr5_frame_bound(w, &i->pose, 0) - 256 || x > tr5_frame_bound(w, &i->pose, 1) + 256 ||
        z < tr5_frame_bound(w, &i->pose, 4) - 256 || z > tr5_frame_bound(w, &i->pose, 5) + 256 ||
        abs(p->y - i->pose.y) > 256 || abs(angle) > 5460 || abs(p->roll) > 1820) {
        if (moving) {
            p->moving = 0;
            p->gun_status = 0;
        }
        return;
    }
    int object = 172 + i->object - 242;
    if (!moving) {
        if (p->selected_inventory < 0) {
            if (w->objects->inventory[object] > 0)
                p->inventory_request = object;
            return;
        }
        if (p->selected_inventory != object)
            return;
    }
    p->interaction = id;
    /* PC 469031 bypasses alignment for the cinematic socket. */
    if (departure || move_to_item(w, p, &i->pose, tr5_frame_bound(w, &i->pose, 4) - 100)) {
        if (w->objects->inventory[object] > 0)
            w->objects->inventory[object]--;
        int goal = p->goal;
        tr5_set_animation(w, p, 134);
        p->state = 43;
        p->goal = (int16_t)goal;
        p->moving = 0;
        p->gun_status = 1;
        p->head_yaw = p->head_pitch = p->torso_yaw = p->torso_pitch = 0;
        i->one_shot = 1;
        i->flags |= 0x20;
    }
    p->selected_inventory = -1;
}
/* PC 489450, position 50a338 and bounds 50a344. The same grip
   works facing either way, but the hatch defines the local offset. */
static void interact_ceiling_hatch(Tr5Motion *w, Tr5Player *p, Tr5Item *i, unsigned input) {
    if (!(input & TR5_ACTION) || i->status == 1 || p->state != 28 || !p->gravity || p->gun_status)
        return;
    const Tr5Player *h = &i->pose;
    int dx = p->x - h->x, dy = p->y - h->y, dz = p->z - h->z;
    if (dy < 0 || dy > 900 || abs(dx) > 1024 || abs(dz) > 1024 ||
        abs(p->pitch) > 1820 || abs(p->roll) > 1820)
        return;
    int sn = tr5_sin(w, h->yaw), cs = tr5_cos(w, h->yaw);
    int x = (dx * cs - dz * sn) >> 14;
    int z = (dx * sn + dz * cs) >> 14;
    int reverse = abs((int16_t)(p->yaw - h->yaw - 32768)) <= 5460;
    if (abs(x) > 256 || z < -768 || z > -256 || (!reverse && abs((int16_t)(p->yaw - h->yaw)) > 5460))
        return;
    p->x = h->x + ((-480 * sn) >> 14);
    p->y = h->y + 1056;
    p->z = h->z + ((-480 * cs) >> 14);
    p->yaw = (int16_t)(h->yaw + (reverse ? 32768 : 0));
    p->head_yaw = p->head_pitch = p->torso_yaw = p->torso_pitch = 0;
    p->gravity = p->fall = 0;
    p->gun_status = 1;
    p->interaction = (int)(i - w->objects->items);
    tr5_animation_only(w, p, 318);
    p->state = 94;
    i->active = i->status = i->pose.goal = 1;
}

/* Floor hatch 4891f0 and floor switch 47e450. The latter can be
   approached from any heading. */
static void interact_floor(Tr5Motion *w, Tr5Player *p, Tr5Item *i, int id, unsigned input) {
    int moving = p->moving && p->interaction == id, hatch = i->object == 109;
    if (!moving && (!(input & TR5_ACTION) || p->state != 2 || p->animation != 103 || p->gun_status ||
                    (hatch ? i->status == 1 : (p->gravity || (i->flags & 0x100)))))
        return;
    Tr5Player target = i->pose;
    if (!hatch)
        target.yaw = p->yaw;
    int dx = p->x - target.x, dz = p->z - target.z;
    int x = (dx * tr5_cos(w, target.yaw) - dz * tr5_sin(w, target.yaw)) >> 14;
    int z = (dx * tr5_sin(w, target.yaw) + dz * tr5_cos(w, target.yaw)) >> 14;
    if (abs(x) > 256 || p->y != target.y || abs(p->pitch) > 1820 || abs(p->roll) > 1820 ||
        abs((int16_t)(p->yaw - target.yaw)) > 5460 || (hatch ? (z < -1024 || z > -256) : abs(z) > 512)) {
        if (moving)
            p->moving = p->gun_status = 0;
        return;
    }
    p->interaction = id;
    if (!move_to_item(w, p, &target, hatch ? -655 : -148))
        return;
    tr5_animation_only(w, p, hatch ? 317 : 339);
    p->state = hatch ? 93 : 104;
    p->moving = 0;
    p->gun_status = 1;
    p->head_yaw = p->head_pitch = p->torso_yaw = p->torso_pitch = 0;
    i->active = i->status = 1;
    if (hatch)
        i->pose.goal = 1;
}
/* 468770. A pickup can rest on either a room static or a moving pedestal. */
static int pedestal_bounds(const Tr5Motion *w, const Tr5Item *item, int b[6]) {
    const Tr5Player *p = &item->pose;
    int bounds[6];
    if (!tr5_frame_bounds(w, p, bounds))
        return 0;
    for (unsigned k = 0; k < w->nstatic; k++) {
        const Tr5Static *s = w->statics + k;
        if (s->broken || s->room != p->room || s->x != p->x || s->z != p->z)
            continue;
        if ((!s->bounds[0] && !s->bounds[1]) || bounds[0] > s->bounds[1] || bounds[1] < s->bounds[0] ||
            bounds[4] > s->bounds[5] || bounds[5] < s->bounds[4])
            continue;
        for (int n = 0; n < 6; n++)
            b[n] = s->bounds[n];
        return 1;
    }
    for (unsigned k = w->objects->nitems; k > 0; k--) {
        const Tr5Item *j = w->objects->items + k - 1;
        if (j == item || tr5_is_pickup(j->object) || j->pose.room != p->room || j->pose.x != p->x ||
            j->pose.z != p->z || j->pose.y < p->y || (j->object == 395 && j->trap_age != 5))
            continue;
        if (j->collidable && tr5_frame_bounds(w, &j->pose, b))
            return 1;
    }
    return 0;
}
/* PickupCollision 467c00. The item remains in the world until the
   appropriate frame of the pry, pedestal or handle animation. */
static void interact_raised_pickup(Tr5Motion *w, Tr5Player *p, Tr5Item *i, int id, unsigned input) {
    int kind = i->trigger & 63, pry = kind == 2, handle = kind == 9;
    int anim = handle ? 471 : pry ? 419 : 425;
    int collect = handle ? 183 : pry ? 123 : 29;
    if ((unsigned)anim >= w->na)
        return;
    if (p->interaction == id && p->state == 39 && p->animation == anim) {
        if (p->frame == w->animations[anim].base + collect) {
            /* PC 43a240 remaps these world pickups only, never script grants. */
            int file = w->objects->script.file_id;
            int bar = (file == 5 && i->object == 172) || (file == 10 && i->object == 174);
            tr5_inventory_add(w, p, bar ? 240 : i->object);
            i->hidden = 1;
            i->status = 3;
            i->active = 0;
            i->flags |= (i->trigger & 0xc0) ? 0x20 : 0x8000;
        }
        return;
    }
    int moving = p->moving && p->interaction == id;
    if (!moving && ((!(input & TR5_ACTION) && !(pry && p->selected_inventory >= 0)) || p->state != 2 ||
                    p->animation != 103 || p->gun_status))
        return;
    Tr5Player target = i->pose;
    if (!pry && !handle)
        target.yaw = p->yaw;
    int dx = p->x - target.x, dz = p->z - target.z, dy = p->y - target.y;
    int x = (dx * tr5_cos(w, target.yaw) - dz * tr5_sin(w, target.yaw)) >> 14;
    int z = (dx * tr5_sin(w, target.yaw) + dz * tr5_cos(w, target.yaw)) >> 14;
    /* PC 46818b, bounds 509b64 and local offset (-224, 0, 240). */
    int b[6] = {0};
    if (abs(p->pitch) > 1820 || p->roll || abs((int16_t)(p->yaw - target.yaw)) > 5460 ||
        (handle ? (x < -512 || x > 0 || abs(dy) > 100 || z < 0 || z > 512)
         : pry ? (abs(x) > 256 || abs(dy) > 100 || z < 200 || z > 512)
             : (abs(dx) > 2048 || abs(dz) > 2048 || dy < -640 || !pedestal_bounds(w, i, b) || x < b[0] ||
                x > b[1] || z < -511 || z > b[5] + 320))) {
        if (moving)
            p->moving = p->gun_status = 0;
        return;
    }
    if (pry && !moving) {
        if (p->selected_inventory != 240) {
            if (p->selected_inventory < 0 && w->objects->inventory[240])
                p->inventory_request = 240;
            return;
        }
        p->selected_inventory = -1;
    }
    p->interaction = id;
    if (handle) {
        target.x += mul_shift(tr5_cos(w, target.yaw), -224, 14);
        target.z += mul_shift(tr5_sin(w, target.yaw), 224, 14);
    }
    if (!move_to_item(w, p, &target, handle ? 240 : pry ? 215 : -200 - b[5]))
        return;
    tr5_animation_only(w, p, anim);
    p->state = 39;
    p->gun_status = 1;
    p->moving = 0;
    if (pry || handle) {
        i->active = i->status = 1;
        if (pry)
            tr5_item_animate(w, i);
    }
}
/* PCTomb5 465fe0. The marker faces out of the rope, so mounting
   reverses its yaw while an approaching walker uses its actual yaw. */
static void interact_rope(Tr5Motion *w, Tr5Player *p, Tr5Item *i, int id, unsigned input) {
    Tr5Player target = i->pose;
    int dx = p->x - target.x, dz = p->z - target.z;
    if (p->state == 121 && p->goal != 125 && p->yaw == target.yaw && abs(dx) + abs(dz) < 640) {
        p->rope_exit = 1;
        return;
    }
    int moving = p->moving && p->interaction == id;
    if (!moving &&
        (!(input & TR5_ACTION) || p->state != 2 || p->animation != 103 || p->gun_status || i->status))
        return;
    target.yaw = (int16_t)(target.yaw + 32768);
    if (abs(dx) > 256 || abs(dz) > 256 || p->y != target.y || abs((int16_t)(p->yaw - target.yaw)) > 5460 ||
        abs(p->pitch) > 1820 || abs(p->roll) > 1820) {
        if (moving)
            p->moving = p->gun_status = 0;
        return;
    }
    p->interaction = id;
    if (!move_to_item(w, p, &target, 0))
        return;
    tr5_set_animation(w, p, 458);
    p->moving = 0;
    p->head_yaw = p->head_pitch = p->torso_yaw = p->torso_pitch = 0;
    p->rope_delay = 60;
    p->rope_exit = p->rope_balance = 0;
}

/* 44d570. Keep the second random draw conditional on losing balance. */
static void rope_balance(Tr5Motion *w, Tr5Player *p, int mask) {
    if (p->health <= 0) {
        tr5_set_animation(w, p, 454);
        p->state = p->goal = 122;
    }
    if (!p->rope_balance && !(tr5_random_control(w) & mask))
        p->rope_balance = (tr5_random_control(w) & 15) ? 1 : 2;
}

/* 44d610, 44d6e0, 44d800. */
void tr5_tightrope_control(Tr5Motion *w, Tr5Player *p, unsigned input) {
    unsigned reverse = input & (TR5_BACK | TR5_ROLL);
    if (p->state == 119) {
        rope_balance(w, p, 127);
        if (p->state == 122)
            return;
        if (p->rope_balance)
            p->goal = (tr5_random_control(w) & 1) ? 123 : 122;
        else if (input & TR5_FORWARD)
            p->goal = 121;
        else if (reverse && p->animation == 448) {
            tr5_set_animation(w, p, 451);
            rope_balance(w, p, 1);
        }
    } else if (p->state == 121) {
        if (p->rope_delay)
            p->rope_delay--;
        else if (p->rope_exit) {
            Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
            if (q.valid && q.floor == p->y) {
                p->rope_exit = 0;
                p->goal = 125;
            }
        } else
            rope_balance(w, p, 127);
        if (p->state != 122 && p->goal != 125 &&
            (p->rope_balance || ((reverse || !(input & TR5_FORWARD)) && !p->rope_delay && !p->rope_exit)))
            p->goal = 119;
    } else if (p->state == 122 || p->state == 123) {
        int a = p->animation;
        if (a == 454 || a == 457) {
            if (p->frame == w->animations[a].end) {
                int32_t foot[3] = {0};
                if (tr5_cached_joint(&w->objects->lara_joints, p, 6, foot)) {
                    p->x = foot[0];
                    p->y = foot[1] + 75;
                    p->z = foot[2];
                }
                tr5_set_animation(w, p, 23);
                p->fall = 81;
                p->gravity = 1;
                p->gun_status = 0;
            }
            return;
        }
        if (p->rope_delay)
            p->rope_delay--;
        if (a != 452 && a != 455)
            return;
        if ((input & (a == 452 ? TR5_RIGHT : TR5_LEFT)) && !p->rope_delay) {
            p->frame = (int16_t)(w->animations[a + 1].base + w->animations[a].end - p->frame);
            p->animation = (int16_t)(a + 1);
            p->state = 127;
            p->goal = 119;
            p->rope_balance--;
        } else if ((input & (a == 452 ? TR5_LEFT : TR5_RIGHT)) && p->rope_delay < 10)
            p->rope_delay += (tr5_random_control(w) & 3) + 2;
    }
}

void tr5_interact(Tr5Motion *w, Tr5Player *p, unsigned input) {
    for (uint32_t j = 0; j < w->objects->nitems; j++) {
        Tr5Item *i = &w->objects->items[j];
        if (i->hidden || !i->collidable || w->objects->pickup_owner[j] >= 0)
            continue;
        if (p->water_status == 1) {
            if (tr5_is_pickup(i->object) && i->object != 241 && i->object != 354 && (i->trigger & 63) != 5)
                underwater_pickup(w, p, i, (int)j, input);
            continue;
        }
        if (i->object == 154) {
            interact_rope(w, p, i, (int)j, input);
            continue;
        }
        if (i->object == 105) {
            if (!i->trigger && !i->trap_age && p->y == i->pose.y && (p->x >> 10) == (i->pose.x >> 10) &&
                (p->z >> 10) == (i->pose.z >> 10)) {
                i->active = i->status = 1;
                i->flags |= 0x3e00;
            }
            continue;
        }
        if (i->object == 111) {
            interact_ceiling_hatch(w, p, i, input);
            continue;
        }
        if (i->object == 109 || i->object == 282) {
            interact_floor(w, p, i, (int)j, input);
            continue;
        }
        if (tr5_searchable(i->object)) {
            interact_search(w, p, i, (int)j, input);
            continue;
        }
        if (i->object == 283) {
            interact_rotating_switch(w, p, i, (int)j, input);
            continue;
        }
        if (i->object >= 258 && i->object <= 265) {
            if (i->object == 265 && i->trigger == 1 && i->timer > 0 && !--i->timer)
                i->mesh_bits = 2;
            interact_key(w, p, i, (int)j, input);
            continue;
        }
        if (i->object >= 242 && i->object <= 249) {
            interact_puzzle(w, p, i, (int)j, input);
            continue;
        }
        if (i->object >= 284 && i->object <= 310 && tr5_is_door(i->object) && i->trigger == 2) {
            interact_pry_door(w, p, i, (int)j, input);
            continue;
        }
        if (i->object == 326) {
            interact_kick_door(w, p, i, (int)j, input);
            continue;
        }
        int kind = i->trigger & 63;
        if (tr5_is_pickup(i->object) && (kind == 2 || kind == 4 || kind == 9)) {
            interact_raised_pickup(w, p, i, (int)j, input);
            continue;
        }
        int wall = i->object == 274 && i->trigger >= 8;
        if (!wall && !tr5_is_pickup(i->object) && !(i->object >= 266 && i->object <= 271))
            continue;
        if (!wall && (tr5_is_pickup(i->object)
                          ? (i->trigger & 63) != 0
                          : (i->trigger < 0 || i->trigger > 3 || (i->trigger == 3 && i->pose.state == 1))))
            continue;
        Tr5Player target = i->pose;
        int pickup = tr5_is_pickup(i->object);
        if (pickup)
            target.yaw = p->yaw;
        int dx = p->x - target.x, dz = p->z - target.z;
        if (abs(dx) > 1024 || abs(dz) > 1024 || abs(p->y - target.y) > 200)
            continue;
        int x = (dx * tr5_cos(w, target.yaw) - dz * tr5_sin(w, target.yaw)) >> 14,
            z = (dx * tr5_sin(w, target.yaw) + dz * tr5_cos(w, target.yaw)) >> 14;
        int ready =
            (input & TR5_ACTION) && ((p->state == 2 && p->animation == 103 && !p->gun_status) ||
                                     (pickup && ((p->state == 71 && p->animation == 222 && !p->gun_status) ||
                                                 (p->state == 80 && p->animation == 263))));
        if (ready || (p->moving && p->interaction == (int)j)) {
            int reverse = 0;
            int angle = (int16_t)(p->yaw - target.yaw - (reverse ? 32768 : 0));
            int valid;
            if (pickup)
                valid = abs(x) <= 256 && abs(z) <= 256;
            else {
                int margin = i->trigger ? 512 : 200;
                valid = p->y == target.y && abs(angle) <= 5460 && abs(p->roll) <= 1820 &&
                        x >= tr5_frame_bound(w, &target, 0) - 256 &&
                        x <= tr5_frame_bound(w, &target, 1) + 256 &&
                        z >= tr5_frame_bound(w, &target, 4) - margin &&
                        z <= tr5_frame_bound(w, &target, 5) + margin;
            }
            if (!pickup && (!p->moving) && (i->status || i->flags & 0x100 || i->trigger < 0))
                valid = 0;
            if (!valid) {
                if (p->interaction == (int)j) {
                    p->moving = 0;
                    p->gun_status = 0;
                }
                continue;
            }
            p->interaction = (int)j;
            if (pickup && p->state == 80) {
                p->goal = 71;
                continue;
            }
            if (pickup && p->state == 71) {
                p->x = target.x + mul_shift(tr5_sin(w, target.yaw), -100, 14);
                p->z = target.z + mul_shift(tr5_cos(w, target.yaw), -100, 14);
                int goal = p->goal;
                tr5_set_animation(w, p, 291);
                p->goal = (int16_t)goal;
                p->gun_status = 1;
                p->moving = 0;
                continue;
            }
            if (reverse)
                p->yaw = (int16_t)(p->yaw + 32768);
            int reached = move_to_item(w, p, &target,
                                       pickup ? -100
                                              : tr5_frame_bound(w, &target, 4) - (wall              ? 96
                                                                                  : i->trigger == 3 ? 256
                                                                                  : i->trigger      ? 128
                                                                                                    : 64));
            if (reverse)
                p->yaw = (int16_t)(p->yaw + 32768);
            if (reached) {
                p->moving = 0;
                p->gun_status = 1;
                int goal = p->goal;
                if (pickup) {
                    tr5_set_animation(w, p, 135);
                    p->goal = (int16_t)goal;
                } else if (!wall && i->trigger == 3) {
                    /* PC 47dd76 / 47decb. One-way switch with extended reach. */
                    tr5_animation_only(w, p, 413);
                    p->state = 40;
                    p->goal = (int16_t)goal;
                } else if (wall) {
                    if (!i->pose.state) {
                        tr5_animation_only(w, p, 470);
                        p->state = 40;
                    }
                } else {
                    tr5_animation_only(w, p, i->trigger ? 325 : i->pose.state == 1 ? 63 : 64);
                    p->state = i->trigger ? 98 : i->pose.state == 1 ? 41 : 40;
                    p->goal = (int16_t)goal;
                }
                if (!pickup) {
                    i->pose.goal = (int16_t)(i->pose.state == 1 ? 0 : 1);
                    i->active = 1;
                    i->status = 1;
                    i->flags |= 0x20;
                    tr5_item_animate(w, i);
                }
            }
        } else if (pickup && p->interaction == (int)j && p->state == 39 &&
                   (p->frame == w->animations[135].base + 15 || p->frame == w->animations[291].base + 20)) {
            i->hidden = 1;
            i->status = 3;
            if (i->trigger & 0xc0)
                i->flags |= 0x20;
            tr5_inventory_add(w, p, i->object);
        }
    }
}
