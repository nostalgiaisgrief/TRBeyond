#include "tr5_combat.h"
#include "tr5_player_internal.h"
#include "tr5_weapons.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
void tr5_firing_view(const Tr5Motion *w, Tr5Player *p, int pitch, int yaw, int roll, const int32_t origin[3],
                     float aspect, const int32_t phases[6], int32_t view[12]) {
    int sp = tr5_sin(w, pitch), cp = tr5_cos(w, pitch), sy = tr5_sin(w, yaw), cy = tr5_cos(w, yaw),
        sr = tr5_sin(w, roll), cr = tr5_cos(w, roll);
    int a = mul_shift(sy, sp, 14), b = mul_shift(cy, sp, 14);
    view[0] = mul_shift(a, sr, 14) + mul_shift(cr, cy, 14);
    view[1] = mul_shift(sr, cp, 14);
    view[2] = mul_shift(b, sr, 14) - mul_shift(cr, sy, 14);
    view[4] = mul_shift(a, cr, 14) - mul_shift(sr, cy, 14);
    view[5] = mul_shift(cr, cp, 14);
    view[6] = mul_shift(b, cr, 14) + mul_shift(sr, sy, 14);
    view[8] = mul_shift(sy, cp, 14);
    view[9] = -sp;
    view[10] = mul_shift(cy, cp, 14);
    if (p->poison != p->poison_target) {
        p->poison = (int16_t)(p->poison + ((p->poison_target - p->poison) >> 4));
        if (abs(p->poison_target - p->poison) < 16)
            p->poison = p->poison_target;
    }
    if (p->poison >= 256 && phases) {
        int scale[3];
        for (int c = 0; c < 3; c++)
            scale[c] = 16384 + mul_shift(tr5_sin(w, phases[c * 2]) / 4 + tr5_sin(w, phases[c * 2 + 1]) / 4,
                                         p->poison - 256, 12);
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++)
                view[r * 4 + c] = mul_shift(view[r * 4 + c], scale[c], 14);
    }
    view[3] = origin[0];
    view[7] = origin[1];
    view[11] = origin[2];
    for (int c = 0; c < 3; c++)
        view[4 + c] = (int32_t)((double)view[4 + c] * (double)aspect);
}
int tr5_hit_target(Tr5Item *item, uint16_t object_flags, int damage, int explosive, int has_creature) {
    item->hit_status = 1;
    if (has_creature)
        item->hurt_by_lara = 1;
    int health = item->pose.health;
    if ((object_flags & 0x1000) && !explosive && health != -16384)
        return 0;
    int killed = health > 0 && health <= damage;
    item->pose.health = (int16_t)((uint32_t)health - (uint32_t)damage);
    return killed;
}
/* FireWeapon 453580: ammo, angular spread and nearest target sphere in shot
   space. World obstruction, sphere transforms and damage remain caller work. */
Tr5Shot tr5_bullet_begin(int16_t *ammo, int16_t spread, int16_t pitch, int16_t yaw, int random_pitch,
                         int random_yaw) {
    Tr5Shot shot = {.sphere = -1, .distance = 20480, .pitch = pitch, .yaw = yaw};
    if (!*ammo)
        return shot;
    shot.fired = 1;
    if (*ammo != -1)
        *ammo = (int16_t)(*ammo - 1);
    shot.pitch =
        (int16_t)(pitch + (int32_t)((uint32_t)(random_pitch - 16384) * (uint32_t)(int32_t)spread) / 65536);
    shot.yaw = (int16_t)(yaw + (int32_t)((uint32_t)(random_yaw - 16384) * (uint32_t)(int32_t)spread) / 65536);
    return shot;
}
void tr5_bullet_spheres(Tr5Shot *shot, const Tr5ShotSphere *spheres, int count) {
    if (!shot->fired)
        return;
    shot->sphere = -1;
    shot->distance = 20480;
    int32_t nearest = INT32_MAX;
    for (int k = 0; k < count; k++) {
        const Tr5ShotSphere *s = &spheres[k];
        int32_t ax = s->x < 0 ? (int32_t)(0u - (uint32_t)s->x) : s->x,
                ay = s->y < 0 ? (int32_t)(0u - (uint32_t)s->y) : s->y;
        int32_t square = (int32_t)((uint32_t)s->x * (uint32_t)s->x + (uint32_t)s->y * (uint32_t)s->y),
                r2 = (int32_t)((uint32_t)s->radius * (uint32_t)s->radius);
        int32_t distance = (int32_t)((uint32_t)s->z - (uint32_t)s->radius);
        if (ax < s->radius && ay < s->radius && s->z > s->radius && square <= r2 && distance < nearest) {
            nearest = distance;
            shot->sphere = k;
            shot->distance = distance;
        }
    }
}
Tr5Shot tr5_bullet_geometry(const Tr5Motion *w, Tr5Player *p, const Tr5Item *target, int type, int muzzle_y,
                            int16_t pitch, int16_t yaw, int random_pitch, int random_yaw, float aspect,
                            const int32_t phases[6], const int16_t *joints, int joint_count,
                            int32_t endpoint[3]) {
    Tr5Shot shot = {.sphere = -1, .distance = 20480, .pitch = pitch, .yaw = yaw};
    if (type < 1 || type > 3)
        return shot;
    shot = tr5_bullet_begin(&p->weapon.ammo[type], tr5_weapon_info(type)->spread, pitch, yaw, random_pitch,
                            random_yaw);
    if (!shot.fired)
        return shot;
    int32_t origin[3] = {p->x, muzzle_y, p->z}, view[12];
    tr5_firing_view(w, p, shot.pitch, shot.yaw, 0, origin, aspect, phases, view);
    Tr5ShotSphere spheres[32];
    int count = target ? tr5_item_spheres_view(w, target, 0, joints, joint_count, view, origin, spheres) : 0;
    tr5_bullet_spheres(&shot, spheres, count);
    for (int k = 0; k < 3; k++)
        endpoint[k] = (int32_t)((uint32_t)origin[k] + (uint32_t)mul_shift(view[8 + k], shot.distance, 14));
    return shot;
}

/* PC object setup 4737c0, 476360 and 475d40, run with each campaign model set. */
void tr5_combat_item(Tr5Item *i) {
    static const int16_t health[90] = {[33] = 24,  [35] = 24, [37] = 24,  [39] = 24,   [41] = 18,
                                       [45] = 60,  [47] = 60, [49] = 24,  [51] = 26,   [55] = 24,
                                       [57] = 40,  [59] = 20, [61] = 300, [63] = 30,   [67] = 50,
                                       [69] = 24,  [71] = 16, [73] = 100, [77] = 4000, [79] = 100,
                                       [81] = 100, [83] = 35, [85] = 24,  [87] = 35,   [89] = 12};
    unsigned id = i->object;
    if (id >= 90 || !health[id])
        return;
    i->pose.health = health[id];
    i->combat_flags = id == 39 || id == 63 || id == 67 ? 0x1c7b
                      : id == 61                       ? 0x87b
                      : id == 79                       ? 0x57b
                      : id == 81                       ? 0x1d7b
                                                       : 0x47b;
}
void tr5_combat_model(Tr5Objects *o, const Tr5World *level, unsigned id, const uint8_t *src) {
    if ((id >= 90 && id != 272 && id != 273) || (id < 33 && id != 0 && id != 8))
        return;
    uint16_t count, first;
    uint32_t bone;
    memcpy(&count, src + 4, 2);
    memcpy(&first, src + 6, 2);
    memcpy(&bone, src + 8, 4);
    if (!count || count > 32 || first + count > level->mesh_offsets.count)
        return;
    Tr5Skeleton *s = &o->skeletons[tr5_skeleton_slot(id)];
    if (count > 1) {
        if (bone > level->bones.count || level->bones.count - bone < 4u * (count - 1))
            return;
        memcpy(s->bones, level->bones.data + 4 * bone, 16 * (count - 1));
    }
    for (int k = 0; k < count; k++) {
        uint32_t off;
        int16_t sphere[4];
        memcpy(&off, level->mesh_offsets.data + 4 * (first + k), 4);
        if ((uint64_t)off + 8 > 2ull * level->mesh_words.count)
            return;
        memcpy(sphere, level->mesh_words.data + off, 8);
        for (int c = 0; c < 4; c++)
            s->spheres[k][c] = sphere[c];
    }
    /* PC object setup 4737c0 enables these animated axes in the bone table. */
    if (id == 81 && count >= 3) {
        s->bones[0][0] |= 4;
        s->bones[1][0] |= 4;
    }
    if (id == 85 && count >= 21)
        s->bones[19][0] |= 8;
    if ((id == 37 || id == 49 || id == 51 || id == 83) && count >= 15) {
        s->bones[6][0] |= 12;
        s->bones[13][0] |= 12;
    }
    if ((id == 45 || id == 47) && count >= 9) {
        s->bones[6][0] |= 12;
        s->bones[7][0] |= 12;
    }
    if (id == 61 && count >= 15) {
        s->bones[6][0] |= 12;
        s->bones[13][0] |= 12;
    }
    if (id == 63 && count >= 10) {
        s->bones[0][0] |= 8;
        s->bones[8][0] |= 28;
    }
    s->count = count;
}
typedef struct {
    Tr5Motion *world;
    Tr5Player *player;
    int muzzle_y;
} ShotContext;
static int fire_round(void *context, int type, int target, int16_t yaw, int16_t pitch) {
    ShotContext *c = context;
    Tr5Motion *w = c->world;
    Tr5Player *p = c->player;
    if (!p->weapon.ammo[type])
        return 0;
    int rp = tr5_random_control(w);
    int ry = tr5_random_control(w);
    Tr5Item *item =
        target > 0 && (unsigned)target <= w->objects->nitems ? &w->objects->items[target - 1] : NULL;
    int32_t end[3], phases[6] = {0};
    Tr5Shot shot =
        tr5_bullet_geometry(w, p, item, type, c->muzzle_y, pitch, yaw, rp, ry, 1.f, phases, NULL, 0, end);
    /* FireWeapon calls 41a170 on misses as well as hits (4537bb / 45384c). */
    Tr5Point from = {p->x, c->muzzle_y, p->z, p->room}, to = {end[0], end[1], end[2], p->room};
    Tr5LosRooms rooms = {0};
    /* 41a19a traces a copy to collect rooms; 41a201 tests the original endpoint. */
    Tr5Point clipped = to;
    int clear = tr5_weapon_los(w, from, &clipped, &rooms);
    tr5_hit_scenery(w, from, to, &rooms, 2);
    if (!clear || !item || shot.sphere < 0)
        return -1;
    tr5_hit_target(item, item->combat_flags, tr5_weapon_info(type)->damage, 0, item->creature_active);
    return 1;
}
void tr5_weapon_tick(Tr5Motion *w, Tr5Player *p, unsigned input) {
    Tr5Objects *o = w->objects;
    Tr5WeaponContext ctx = {.automatic = 1, .aim_camera_type = p->looking ? 2 : 0};
    if (p->gun_status == 4) {
        for (int k = 0; k < 5; k++)
            ctx.slots[k] = o->slots[k] - 1;
        int32_t muzzle[3] = {0};
        tr5_cached_joint(&o->lara_joints, p, 11, muzzle);
        ctx.muzzle_y = muzzle[1];
    }
    ShotContext c = {w, p, ctx.muzzle_y};
    tr5_small_weapon_tick(w, p, input, &ctx, fire_round, &c);
}
