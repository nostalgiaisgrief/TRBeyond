#include "tr5_sight.h"
#include <stddef.h>
#include <math.h>
#include "../objects/tr5_objects_internal.h"

static int limit(int x, int max) { return x < -max ? -max : x > max ? max : x; }

/* 414972 and 44d338 / 44d46a. Keep scope adjustments out of normal look. */
unsigned tr5_sight_input(Tr5Motion *w, Tr5Player *p, unsigned input) {
    Tr5Sight *s = &w->objects->sight;
    if (s->cooldown)
        s->cooldown--;
    if (!(input & TR5_LOOK) || p->gun_status != 4 || p->weapon.type != 2 || !(p->weapon.owned[2] & 4) ||
        p->health <= 0 ||
        !((p->state == 2 && p->animation == 103) ||
          (p->animation == 222 && p->goal == 71 && !(input & TR5_CROUCH)))) {
        if (s->zoom) {
            s->zoom = 0;
            p->head_yaw = p->head_pitch = p->torso_pitch = p->torso_yaw = 0;
        }
        return input;
    }
    if (!s->zoom)
        s->zoom = 128;
    int step = 91 * (1792 - s->zoom);
    if (input & TR5_LEFT) {
        if (p->head_yaw > -8008)
            p->head_yaw -= step / 384;
    } else if ((input & TR5_RIGHT) && p->head_yaw < 8008)
        p->head_yaw += step / 384;
    if (input & TR5_FORWARD) {
        if (p->head_pitch > -6370)
            p->head_pitch -= step / 768;
    } else if ((input & TR5_BACK) && p->head_pitch < 5460)
        p->head_pitch += step / 768;
    s->fire = (input & TR5_ACTION) != 0;
    s->adjust = (input & TR5_WALK) ? 32 : 64;
    if (input & TR5_SPRINT)
        s->adjust = -s->adjust;
    else if (!(input & TR5_CROUCH))
        s->adjust = 0;
    return TR5_LOOK;
}
/* 4197d7..4199ee resolves individual visible mesh spheres by centre distance. */
static void shoot(Tr5Motion *w, Tr5Player *lara, Tr5Point a, Tr5Point b, const Tr5LosRooms *rooms) {
    Tr5Objects *o = w->objects;
    Tr5Item *hit = NULL;
    int mesh = 0;
    double dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z, len = dx * dx + dy * dy + dz * dz;
    double best = len;
    for (unsigned j = 0; j < o->nitems; j++) {
        Tr5Item *i = o->items + j;
        if (i->hidden || i->status == 3 ||
            (!i->combat_flags && i != o->head.owner && i->object != 272 && i->object != 273))
            continue;
        int room = 0;
        while (room < rooms->count && rooms->rooms[room] != i->pose.room)
            room++;
        if (room == rooms->count && i->pose.room != a.room)
            continue;
        Tr5Matrix m[32];
        int count = tr5_actor_pose(w, i, m, 1);
        for (int k = 0; k < count; k++) {
            if (!(i->mesh_bits & (1u << k)))
                continue;
            const int32_t *c = o->skeletons[tr5_skeleton_slot(i->object)].spheres[k];
            const float *v = m[k].m;
            double x = i->pose.x - a.x + v[0] * c[0] + v[4] * c[1] + v[8] * c[2] + v[12];
            double y = i->pose.y - a.y + v[1] * c[0] + v[5] * c[1] + v[9] * c[2] + v[13];
            double z = i->pose.z - a.z + v[2] * c[0] + v[6] * c[1] + v[10] * c[2] + v[14];
            double along = x * dx + y * dy + z * dz, dist = x * x + y * y + z * z;
            if (along <= 0 || dist >= best || dist * len - along * along >= len * c[3] * c[3])
                continue;
            best = dist;
            hit = i;
            mesh = k;
        }
    }
    if (tr5_hit_scenery(w, a, b, rooms, hit ? sqrt(best / len) : 2) || !hit)
        return;
    if (hit == o->head.owner) {
        /* 41a3a9. The head's shatter mask is 6. */
        if ((1u << mesh) & 6) {
            hit->mesh_bits &= ~(1u << mesh);
            int pos[3];
            if (tr5_actor_point(w, hit, mesh, 0, 0, 0, pos))
                tr5_impact(o, pos[0], pos[1], pos[2], 2);
        }
    } else if (hit->object == 272 || hit->object == 273) {
        if (mesh + 1 == o->skeletons[tr5_skeleton_slot(hit->object)].count)
            tr5_shoot_switch(w, lara, hit, mesh);
    } else
        tr5_hit_target(hit, hit->combat_flags, tr5_weapon_info(2)->damage, 0, hit->creature_active);
}
/* 40fc20. Scope and bullet share one ray. */
void tr5_sight_tick(Tr5Motion *w, Tr5Player *p) {
    Tr5Sight *s = &w->objects->sight;
    int yaw = p->yaw + limit(2 * p->head_yaw, 14560), pitch = limit(-2 * p->head_pitch, 13650);
    Tr5Query q = tr5_query(w, p->room, p->x, p->y - 512, p->z);
    int y = p->y - 768;
    if (q.valid && q.ceiling != TR5_NO_HEIGHT && q.ceiling > y)
        y = q.ceiling + 64;
    s->pos = (Tr5Point){p->x, y, p->z, q.valid ? q.room : p->room};
    int r = tr5_cos(w, pitch) * 20736 >> 14;
    s->target = (Tr5Point){p->x + (tr5_sin(w, yaw) * r >> 14), y - (tr5_sin(w, pitch) * 20736 >> 14),
                           p->z + (tr5_cos(w, yaw) * r >> 14), s->pos.room};
    s->zoom += s->adjust;
    if (s->zoom < 128)
        s->zoom = 128;
    if (s->zoom > 1536)
        s->zoom = 1536;
    if (!s->fire || s->cooldown || !p->weapon.ammo[2])
        return;
    s->cooldown = 16;
    if (p->weapon.ammo[2] > 0)
        p->weapon.ammo[2]--;
    p->weapon.shots++;
    Tr5Point end = s->target;
    Tr5LosRooms rooms = {0};
    tr5_weapon_los(w, s->pos, &end, &rooms);
    shoot(w, p, s->pos, s->target, &rooms);
}
