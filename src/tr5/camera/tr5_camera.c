#include "tr5_camera.h"
#include "../objects/tr5_objects.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <math.h>
static Tr5Query query(const Tr5Motion *w, Tr5Point p) { return tr5_query(w, p.room, p.x, p.y, p.z); }
static int valid(Tr5Query q) { return q.valid && q.ceiling < q.floor; }
static int inside(Tr5Query q, int y) { return valid(q) && y >= q.ceiling && y <= q.floor; }
static void room(const Tr5Motion *w, Tr5Point *p) { p->room = query(w, *p).room; }
int tr5_camera_los(const Tr5Motion *w, Tr5Point start, Tr5Point *end, int push) {
    int dx = (end->x - start.x) >> 3, dy = (end->y - start.y) >> 3, dz = (end->z - start.z) >> 3, seen = 0,
        blocked = 0, saved = start.room, n;
    for (n = 0; n < 8; n++) {
        saved = start.room;
        Tr5Query q = query(w, start);
        start.room = q.room;
        if (valid(q)) {
            if (start.y > q.floor) {
                if (start.y - q.floor >= push) {
                    blocked = 1;
                    break;
                }
                start.y = q.floor;
            }
            if (start.y < q.ceiling) {
                if (q.ceiling - start.y >= push) {
                    blocked = 1;
                    break;
                }
                start.y = q.ceiling;
            }
            seen = 1;
        } else if (seen) {
            blocked = 1;
            break;
        }
        start.x += dx;
        start.y += dy;
        start.z += dz;
    }
    if (n) {
        start.x -= dx;
        start.y -= dy;
        start.z -= dz;
    }
    start.room = saved;
    room(w, &start);
    *end = start;
    return !blocked;
}
static void vertical(const Tr5Motion *w, Tr5Point *p) {
    Tr5Query q = query(w, *p);
    if (!valid(q))
        return;
    if (p->y - 255 < q.ceiling && p->y + 255 > q.floor)
        p->y = (q.ceiling + q.floor) >> 1;
    else if (p->y + 255 > q.floor)
        p->y = q.floor - 255;
    else if (p->y - 255 < q.ceiling)
        p->y = q.ceiling + 255;
}
int tr5_camera_bounds(const Tr5Motion *w, Tr5Point *p, int radius, int first) {
    Tr5Point t = *p, a;
    if (first)
        vertical(w, &t);
    a = t;
    a.x -= radius;
    if (!inside(query(w, a), t.y))
        t.x = (t.x & ~1023) + radius;
    a = t;
    a.z -= radius;
    if (!inside(query(w, a), t.y))
        t.z = (t.z & ~1023) + radius;
    a = t;
    a.x += radius;
    if (!inside(query(w, a), t.y))
        t.x = (t.x | 1023) - radius;
    a = t;
    a.z += radius;
    if (!inside(query(w, a), t.y))
        t.z = (t.z | 1023) - radius;
    if (!first)
        vertical(w, &t);
    if (!inside(query(w, t), t.y))
        return 1;
    room(w, &t);
    *p = t;
    return 0;
}
void tr5_camera_chase(const Tr5Motion *w, const Tr5Player *p, Tr5Camera *c) {
    c->elevation += (-1820 - c->elevation) >> 3;
    int horiz = (tr5_cos(w, c->elevation) * 1536) >> 14;
    room(w, &c->target);
    if (!inside(query(w, c->target), c->target.y)) {
        c->target = c->old_target;
        c->invalid++;
    } else
        c->invalid = 0;
    Tr5Point candidates[5];
    int best = 0, cost = INT_MAX;
    for (int i = 0; i < 5; i++) {
        int angle = i ? (i - 1) * 16384 : p->yaw;
        Tr5Point *t = &candidates[i];
        *t = c->target;
        t->x -= (tr5_sin(w, angle) * horiz) >> 14;
        t->z -= (tr5_cos(w, angle) * horiz) >> 14;
        t->y += (tr5_sin(w, c->elevation) * 1536) >> 14;
        int los = tr5_camera_los(w, c->target, t, 200);
        if (!i) {
            int dx = t->x - c->target.x, dz = t->z - c->target.z;
            if (los || dx * dx + dz * dz > 768 * 768)
                break;
        } else if (los) {
            Tr5Point temp = c->pos;
            if (tr5_camera_los(w, *t, &temp, 0)) {
                int dx = t->x - c->pos.x, dz = t->z - c->pos.z, d = dx * dx + dz * dz;
                if (d < cost) {
                    best = i;
                    cost = d;
                }
            }
        }
    }
    Tr5Point ideal = candidates[best];
    tr5_camera_bounds(w, &ideal, 384, 1);
    /* MoveCamera caches the ideal when the player and target have not changed. */
    if (c->cached && c->elevation == c->previous_elevation && p->x == c->previous.x &&
        p->y == c->previous.y && p->z == c->previous.z && p->yaw == c->previous.yaw &&
        p->roll == c->previous.roll && p->state == c->previous.state && p->goal == c->previous.goal &&
        c->target.x == c->old_target.x && c->target.y == c->old_target.y && c->target.z == c->old_target.z)
        ideal = c->ideal;
    c->previous_elevation = c->elevation;
    c->ideal = ideal;
    c->cached = 1;
    c->previous = *p;
    c->pos.x += (ideal.x - c->pos.x) / c->speed;
    c->pos.y += (ideal.y - c->pos.y) / c->speed;
    c->pos.z += (ideal.z - c->pos.z) / c->speed;
    c->pos.room = ideal.room;
    Tr5Query q = query(w, c->pos);
    if (c->pos.y < q.ceiling || c->pos.y > q.floor) {
        tr5_camera_los(w, c->target, &c->pos, 0);
        if (abs(c->pos.x - ideal.x) < 768 && abs(c->pos.y - ideal.y) < 768 && abs(c->pos.z - ideal.z) < 768) {
            Tr5Point temp = c->pos;
            if (!tr5_camera_los(w, ideal, &temp, 0) && ++c->snap >= 8) {
                c->pos = ideal;
                c->snap = 0;
            }
        }
    }
    q = query(w, c->pos);
    if (valid(q))
        vertical(w, &c->pos);
    else
        c->pos = ideal;
    room(w, &c->pos);
}
/* Root LookCamera 0x40dc10: head[0..2] = (0,16,64/0/-64),
   head[3] = (0,0,-1024), head[4] = (0,0,2048) in the cached head matrix. */
void tr5_camera_look(const Tr5Motion *w, const Tr5Player *p, Tr5Camera *c, const Tr5Point head[5]) {
    int pitch = (int16_t)(p->head_pitch * 2), yaw = (int16_t)(p->head_yaw * 2);
    if (pitch > 10010)
        pitch = 10010;
    if (pitch < -13650)
        pitch = -13650;
    if (yaw > 14560)
        yaw = 14560;
    if (yaw < -14560)
        yaw = -14560;
    c->look_pitch = abs(pitch - c->look_pitch) < 16 ? pitch : (pitch + c->look_pitch) >> 1;
    c->look_yaw = abs(yaw - c->look_yaw) < 16 ? yaw : (yaw + c->look_yaw) >> 1;
    Tr5Point start = head[0];
    if (!inside(query(w, start), start.y)) {
        start = head[1];
        if (!inside(query(w, start), start.y))
            start = head[2];
    }
    Tr5Point ideal = start, target = head[4];
    int dx = (head[3].x - start.x) >> 3, dy = (head[3].y - start.y) >> 3, dz = (head[3].z - start.z) >> 3, n,
        saved = p->room;
    ideal.room = p->room;
    for (n = 0; n < 8; n++) {
        saved = ideal.room;
        Tr5Query q = query(w, ideal);
        ideal.room = q.room;
        if (!inside(q, ideal.y))
            break;
        ideal.x += dx;
        ideal.y += dy;
        ideal.z += dz;
    }
    if (n) {
        ideal.x -= dx;
        ideal.y -= dy;
        ideal.z -= dz;
    }
    ideal.room = saved;
    const Tr5Player *prev = &c->look_previous;
    if (c->was_look && c->look_pitch == pitch && c->look_yaw == yaw && p->x == prev->x && p->y == prev->y &&
        p->z == prev->z && p->state == prev->state && p->goal == prev->goal) {
        ideal = c->look_ideal;
        target = c->look_target;
    } else {
        c->look_previous = *p;
        c->look_ideal = ideal;
        c->look_target = target;
    }
    tr5_camera_bounds(w, &ideal, 224, 1);
    c->pos.x += (ideal.x - c->pos.x) >> 2;
    c->pos.y += (ideal.y - c->pos.y) >> 2;
    c->pos.z += (ideal.z - c->pos.z) >> 2;
    c->target.x += (target.x - c->target.x) >> 2;
    c->target.y += (target.y - c->target.y) >> 2;
    c->target.z += (target.z - c->target.z) >> 2;
    c->target.room = p->room;
    room(w, &c->pos);
    vertical(w, &c->pos);
    if (!inside(query(w, c->pos), c->pos.y))
        tr5_camera_los(w, c->target, &c->pos, 0);
    if (!inside(query(w, c->pos), c->pos.y)) {
        c->pos = start;
        c->pos.room = p->room;
    }
    room(w, &c->pos);
    c->was_look = 1;
    c->cached = 0;
}
void tr5_camera_tick(const Tr5Motion *w, const Tr5Player *p, Tr5Camera *c) {
    c->old_target = c->target;
    if (p->looking) {
        static const int offsets[5][3] = {{0, 16, 64}, {0, 16, 0}, {0, 16, -64}, {0, 0, -1024}, {0, 0, 2048}};
        Tr5Point head[5];
        for (int i = 0; i < 5; i++) {
            int v[3];
            memcpy(v, offsets[i], sizeof v);
            if (!tr5_head_point(w, p, v))
                return;
            head[i] = (Tr5Point){v[0], v[1], v[2], p->room};
        }
        tr5_camera_look(w, p, c, head);
        return;
    }
    int bounds[6], head[3];
    if (!tr5_frame_bounds(w, p, bounds) || !tr5_head(w, p, head))
        return;
    int head_y = head[1];
    Tr5Point desired = {p->x, (p->y + ((bounds[2] + bounds[3]) >> 1) - 256 + head_y) >> 1, p->z, p->room};
    if (!inside(query(w, desired), desired.y)) {
        desired.x = head[0];
        desired.y = head_y;
        desired.z = head[2];
    }
    if (c->speed != 1 && !c->was_look && c->invalid <= 8) {
        desired.x = c->old_target.x + ((desired.x - c->old_target.x) >> 2);
        desired.y = c->old_target.y + ((desired.y - c->old_target.y) >> 2);
        desired.z = c->old_target.z + ((desired.z - c->old_target.z) >> 2);
    } else if (c->invalid > 8)
        c->invalid = 0;
    room(w, &desired);
    if (abs(desired.x - c->old_target.x) < 4 && abs(desired.y - c->old_target.y) < 4 &&
        abs(desired.z - c->old_target.z) < 4) {
        desired.x = c->old_target.x;
        desired.y = c->old_target.y;
        desired.z = c->old_target.z;
    }
    c->target = desired;
    /* 489590 sets the fixed eye relative to the hatch, even for a
       reverse grip. 44b985 releases it with the hands. */
    if (p->state == 94 && p->gun_status && w->objects &&
        (unsigned)p->interaction < w->objects->nitems &&
        w->objects->items[p->interaction].object == 111) {
        const Tr5Player *h = &w->objects->items[p->interaction].pose;
        c->pos = (Tr5Point){h->x - (tr5_sin(w, h->yaw) >> 4), h->y + 1024,
                            h->z - (tr5_cos(w, h->yaw) >> 4), h->room};
        c->cached = 0;
        c->speed = 1;
        c->was_look = 0;
        return;
    }
    tr5_camera_chase(w, p, c);
    c->speed = 10;
    c->was_look = 0;
}
void tr5_camera_reset(const Tr5Motion *w, const Tr5Player *p, Tr5Camera *c) {
    memset(c, 0, sizeof *c);
    c->pos = (Tr5Point){p->x, p->y - 1024, p->z - 100, p->room};
    c->target = (Tr5Point){p->x, p->y - 1024, p->z, p->room};
    c->speed = 1;
    tr5_camera_tick(w, p, c);
}
