#include "tr5_combat.h"
#include "tr5_player_internal.h"
#include "tr5_weapons.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
static Tr5Query query(const Tr5Motion *w, Tr5Point p) { return tr5_query(w, p.room, p.x, p.y, p.z); }
static void room(const Tr5Motion *w, Tr5Point *p) { p->room = query(w, *p).room; }
int tr5_target_point(const Tr5Motion *w, const Tr5Player *target, int32_t xyz[3]) {
    if (target->animation < 0 || (unsigned)target->animation >= w->na)
        return 0;
    const Tr5Animation *a = &w->animations[target->animation];
    if (!a->rate || a->size < 10 || target->frame < a->base || target->frame > a->end)
        return 0;
    int x = (tr5_best_bound(w, target, 0) + tr5_best_bound(w, target, 1)) / 2,
        z = (tr5_best_bound(w, target, 4) + tr5_best_bound(w, target, 5)) / 2;
    int low = tr5_best_bound(w, target, 2), y = low + (tr5_best_bound(w, target, 3) - low) / 3;
    int sn = tr5_sin(w, target->yaw), cs = tr5_cos(w, target->yaw);
    int32_t rx = (int32_t)((uint32_t)x * (uint32_t)cs + (uint32_t)z * (uint32_t)sn) >> 14;
    int32_t rz = (int32_t)((uint32_t)z * (uint32_t)cs - (uint32_t)x * (uint32_t)sn) >> 14;
    xyz[0] = (int32_t)((uint32_t)target->x + (uint32_t)rx);
    xyz[1] = (int32_t)((uint32_t)target->y + (uint32_t)y);
    xyz[2] = (int32_t)((uint32_t)target->z + (uint32_t)rz);
    return 1;
}
/* phd_GetVectorAngles 4904b0: original integer atan/sqrt and range reduction. */
void tr5_vector_angles(const Tr5Motion *w, int32_t x, int32_t y, int32_t z, int16_t *yaw, int16_t *pitch) {
    *yaw = (int16_t)tr5_angle(w, z, x);
    while (x != (int16_t)x || y != (int16_t)y || z != (int16_t)z) {
        x >>= 2;
        y >>= 2;
        z >>= 2;
    }
    int32_t n = (int32_t)((uint32_t)x * (uint32_t)x + (uint32_t)z * (uint32_t)z), root = 0;
    for (int bit = 0x40000000; bit; bit >>= 2) {
        int trial = root + bit;
        root >>= 1;
        if (trial <= n) {
            n -= trial;
            root |= bit;
        }
    }
    int16_t angle = (int16_t)tr5_angle(w, root, y);
    if ((y > 0 && angle > 0) || (y < 0 && angle < 0))
        angle = (int16_t)-angle;
    *pitch = angle;
}
/* Root LOS 417cf0, zLOS 417dc0, xLOS 4181f0 and ClipTarget 418620.
   Grid boundaries are tested on both sides; the second axis owns the room
   list used later by object ray tests. This differs from camera LOS. */
static int los_mul(int a, int b, int shift) { return (int32_t)((uint32_t)a * (uint32_t)b) >> shift; }
static void los_room(Tr5LosRooms *rooms, int value) {
    if (rooms && (!rooms->count || rooms->rooms[rooms->count - 1] != value) && rooms->count < 1024)
        rooms->rooms[rooms->count++] = value;
}
static int los_axis(const Tr5Motion *w, Tr5Point start, Tr5Point *end, int axis, Tr5LosRooms *rooms) {
    int from = axis ? start.z : start.x, to = axis ? end->z : end->x, delta = to - from;
    if (!delta)
        return 1;
    int side = axis ? start.x : start.z, target_side = axis ? end->x : end->z;
    int ds = (int32_t)((uint32_t)(target_side - side) << 10) / delta,
        dy = (int32_t)((uint32_t)(end->y - start.y) << 10) / delta;
    int step = delta < 0 ? -1 : 1, boundary = delta < 0 ? (from & ~1023) : (from | 1023),
        offset = boundary - from;
    side += los_mul(ds, offset, 10);
    int y = start.y + los_mul(dy, offset, 10), current_room = start.room;
    if (rooms) {
        rooms->count = 0;
        los_room(rooms, current_room);
    }
    while (step < 0 ? boundary > to : boundary < to) {
        Tr5Point p = {axis ? side : boundary, y, axis ? boundary : side, current_room};
        Tr5Query q = query(w, p);
        current_room = q.room;
        los_room(rooms, current_room);
        if (y > q.floor || y < q.ceiling) {
            p.room = current_room;
            *end = p;
            return -1;
        }
        if (axis)
            p.z += step;
        else
            p.x += step;
        p.room = current_room;
        q = query(w, p);
        current_room = q.room;
        los_room(rooms, current_room);
        if (y > q.floor || y < q.ceiling) {
            if (axis)
                p.z = boundary;
            else
                p.x = boundary;
            p.room = current_room;
            *end = p;
            return 0;
        }
        boundary += step * 1024;
        side += step * ds;
        y += step * dy;
    }
    end->room = current_room;
    return 1;
}
static int los_clip(const Tr5Motion *w, Tr5Point start, Tr5Point *end) {
    Tr5Query q = query(w, *end);
    int current_room = q.room, below = end->y > q.floor;
    if (!below) {
        q = query(w, *end);
        current_room = q.room;
        if (end->y >= q.ceiling)
            return 1;
    }
    Tr5Point near = {start.x + los_mul(end->x - start.x, 7, 3), start.y + los_mul(end->y - start.y, 7, 3),
                     start.z + los_mul(end->z - start.z, 7, 3), current_room},
             p = near;
    for (int k = 3; k > 0; k--) {
        p = (Tr5Point){near.x + los_mul(end->x - near.x, k, 2), near.y + los_mul(end->y - near.y, k, 2),
                       near.z + los_mul(end->z - near.z, k, 2), current_room};
        q = query(w, p);
        current_room = q.room;
        if (below ? p.y < q.floor : p.y > q.ceiling)
            break;
    }
    p.room = current_room;
    *end = p;
    return 0;
}
int tr5_weapon_los(const Tr5Motion *w, Tr5Point start, Tr5Point *end, Tr5LosRooms *rooms) {
    end->room = start.room;
    int first, second;
    if (abs(end->z - start.z) > abs(end->x - start.x)) {
        first = los_axis(w, start, end, 0, rooms);
        second = los_axis(w, start, end, 1, rooms);
    } else {
        first = los_axis(w, start, end, 1, rooms);
        second = los_axis(w, start, end, 0, rooms);
    }
    if (!second)
        return 0;
    room(w, end);
    return los_clip(w, start, end) && first == 1 && second == 1;
}
/* LaraTargetInfo 452cc0: caller supplies joint-11 muzzle Y and the original
   weapon angle limits. Acquiring the target is a separate controller stage. */
void tr5_weapon_target_lock(const Tr5Motion *w, Tr5Player *p, const Tr5Player *target, int muzzle_y,
                            const int16_t limits[12]) {
    struct Tr5Equipment *g = &p->weapon;
    if (!target) {
        g->arms[0].lock = g->arms[1].lock = 0;
        g->target_yaw = g->target_pitch = 0;
        return;
    }
    int32_t xyz[3];
    if (!tr5_target_point(w, target, xyz)) {
        g->arms[0].lock = g->arms[1].lock = 0;
        return;
    }
    int16_t yaw, pitch;
    tr5_vector_angles(w, (int32_t)((uint32_t)xyz[0] - (uint32_t)p->x),
                      (int32_t)((uint32_t)xyz[1] - (uint32_t)muzzle_y),
                      (int32_t)((uint32_t)xyz[2] - (uint32_t)p->z), &yaw, &pitch);
    yaw = (int16_t)(yaw - p->yaw);
    pitch = (int16_t)(pitch - p->pitch);
    g->target_yaw = yaw;
    g->target_pitch = pitch;
    Tr5Point start = {p->x, muzzle_y, p->z, p->room}, end = {xyz[0], xyz[1], xyz[2], target->room};
    if (!tr5_weapon_los(w, start, &end, NULL)) {
        g->arms[0].lock = g->arms[1].lock = 0;
        return;
    }
    if (yaw >= limits[0] && yaw <= limits[1] && pitch >= limits[2] && pitch <= limits[3]) {
        g->arms[0].lock = g->arms[1].lock = 1;
        return;
    }
    for (int k = 0; k < 2; k++) {
        const int16_t *b = limits + 4 + k * 4;
        if (g->arms[k].lock && (yaw < b[0] || yaw > b[1] || pitch < b[2] || pitch > b[3]))
            g->arms[k].lock = 0;
    }
}
/* GetNewTarget 452ed0. Native target/history IDs are item index + 1 (zero is
   null), and slots contain the five active creature indices, -1 when empty. */
void tr5_weapon_acquire(const Tr5Motion *w, Tr5Player *p, const int slots[5], const int16_t limits[12],
                        int range, int automatic, int cycle, int disabled, int muzzle_y) {
    struct Tr5Equipment *g = &p->weapon;
    if (disabled) {
        g->target = 0;
        return;
    }
    int count = 0, best = 0, best_angle = 32767, best_distance = INT_MAX;
    Tr5Point start = {p->x, p->y - 650, p->z, p->room};
    for (int k = 0; k < 5; k++) {
        int id = slots[k];
        if (id < 0 || (unsigned)id >= w->objects->nitems)
            continue;
        const Tr5Player *target = &w->objects->items[id].pose;
        if (target->health <= 0)
            continue;
        int dx = target->x - start.x, dy = target->y - start.y, dz = target->z - start.z;
        if (abs(dx) > range || abs(dy) > range || abs(dz) > range)
            continue;
        int distance = (int32_t)((uint32_t)dx * (uint32_t)dx + (uint32_t)dy * (uint32_t)dy +
                                 (uint32_t)dz * (uint32_t)dz);
        if (distance >= (int32_t)((uint32_t)range * (uint32_t)range))
            continue;
        int32_t xyz[3];
        if (!tr5_target_point(w, target, xyz))
            continue;
        Tr5Point end = {xyz[0], xyz[1], xyz[2], target->room};
        if (!tr5_weapon_los(w, start, &end, NULL))
            continue;
        int16_t yaw, pitch;
        tr5_vector_angles(w, xyz[0] - start.x, xyz[1] - start.y, xyz[2] - start.z, &yaw, &pitch);
        yaw = (int16_t)(yaw - p->yaw - p->torso_yaw);
        pitch = (int16_t)(pitch - p->pitch - p->torso_pitch);
        if (yaw < limits[0] || yaw > limits[1] || pitch < limits[2] || pitch > limits[3])
            continue;
        g->candidates[count++] = id + 1;
        int angle = (int16_t)(yaw < 0 ? -yaw : yaw);
        if (angle < best_angle + 0xaaa && distance < best_distance) {
            best = id + 1;
            best_angle = angle;
            best_distance = distance;
        }
    }
    g->candidates[count] = 0;
    if (!count)
        g->target = 0;
    else {
        int present = 0;
        for (int k = 0; k < count; k++)
            if (g->candidates[k] == g->target)
                present = 1;
        if (!present)
            g->target = 0;
        if ((automatic || cycle) && !g->target) {
            g->target = best;
            g->history[0] = 0;
        } else if (cycle) {
            g->target = 0;
            for (int k = 0; k < count; k++) {
                int used = 0;
                for (int h = 0; h < 8 && g->history[h]; h++)
                    if (g->history[h] == g->candidates[k]) {
                        used = 1;
                        break;
                    }
                if (!used) {
                    g->target = g->candidates[k];
                    break;
                }
            }
            if (!g->target) {
                g->target = best;
                g->history[0] = 0;
            }
        }
    }
    if (g->target != g->history[0]) {
        for (int h = 7; h > 0; h--)
            g->history[h] = g->history[h - 1];
        g->history[0] = g->target;
    }
    const Tr5Player *target = g->target > 0 && (unsigned)(g->target - 1) < w->objects->nitems
                                  ? &w->objects->items[g->target - 1].pose
                                  : NULL;
    tr5_weapon_target_lock(w, p, target, muzzle_y, limits);
}
