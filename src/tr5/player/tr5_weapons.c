#include "tr5_combat.h"
#include "tr5_weapons.h"
#include "../objects/tr5_objects.h"
#include <string.h>
/* PCTomb5 44fa20, 44f950 and 44fac0. Arm frames are relative to the weapon, not Lara. */
static void small_arm_frame(const Tr5Motion *w, struct Tr5Equipment *g, Tr5WeaponArm *arm, int frame) {
    const int16_t *t = w->objects->script.gun_frames[g->type];
    int offset = frame < t[2] ? 0 : frame < t[3] ? 1 : frame < t[4] ? 2 : 3;
    arm->frame = (int16_t)frame;
    arm->animation = (int16_t)(w->objects->object_animations[t[0]] + offset);
}
static void weapon_sound(Tr5Player *p, int sound) {
    if (p->nsounds < 16)
        p->sounds[p->nsounds++] = sound;
}
void tr5_small_weapon_meshes(Tr5Player *p, unsigned events) {
    int type = p->weapon.type;
    if (type < 1 || type > 3)
        return;
    if (events & 1) {
        int object = type == 1 ? 1 : type == 3 ? 2 : (p->weapon.owned[2] & 4) ? 12 : 6;
        p->hand_objects[0] = object;
        if (type != 2)
            p->hand_objects[1] = object;
        p->holster = 13;
    }
    if ((events & 2) && type != 2) {
        p->hand_objects[1] = 0;
        p->holster = type == 1 ? 14 : 15;
    }
    if (events & 4) {
        p->hand_objects[0] = 0;
        p->holster = type == 1 ? 14 : type == 3 ? 15 : 16;
    }
}
void tr5_small_weapon_draw(const Tr5Motion *w, Tr5Player *p) {
    struct Tr5Equipment *g = &p->weapon;
    if (g->type < 1 || g->type > 3)
        return;
    g->events = 0;
    const int16_t *t = w->objects->script.gun_frames[g->type];
    int frame = (int16_t)(g->arms[0].frame + 1);
    if (frame < t[2] || frame > t[4] - 1)
        frame = t[2];
    else if (frame == t[3]) {
        g->events |= 1;
        weapon_sound(p, 6);
    } else if (frame == t[4] - 1) {
        p->gun_status = 4;
        g->target = 0;
        for (int k = 0; k < 2; k++) {
            g->arms[k].lock = 0;
            g->arms[k].pitch = g->arms[k].yaw = g->arms[k].roll = 0;
        }
        frame = 0;
    }
    small_arm_frame(w, g, &g->arms[1], frame);
    small_arm_frame(w, g, &g->arms[0], frame);
    tr5_small_weapon_meshes(p, (unsigned)g->events);
}
void tr5_small_weapon_holster(const Tr5Motion *w, Tr5Player *p, unsigned input) {
    struct Tr5Equipment *g = &p->weapon;
    if (g->type < 1 || g->type > 3)
        return;
    g->events = 0;
    const int16_t *t = w->objects->script.gun_frames[g->type];
    int frames[2];
    for (int k = 0; k < 2; k++) {
        Tr5WeaponArm *a = &g->arms[k];
        int frame = a->frame;
        if (frame >= t[4])
            frame = t[1];
        else if (frame > 0 && frame < t[2]) {
            a->yaw = (int16_t)(a->yaw - a->yaw / frame);
            a->pitch = (int16_t)(a->pitch - a->pitch / frame);
            frame--;
        } else if (!frame) {
            a->roll = a->pitch = a->yaw = 0;
            frame = t[4] - 1;
        } else if (frame > t[2]) {
            frame--;
            if (frame == t[3] - 1) {
                g->events |= 2 << k;
                weapon_sound(p, 7);
            }
        }
        frames[k] = frame;
        small_arm_frame(w, g, a, frame);
    }
    if (frames[0] == t[2] && frames[1] == t[2]) {
        p->gun_status = 0;
        g->arms[0].frame = g->arms[1].frame = 0;
        g->target = 0;
        g->arms[0].lock = g->arms[1].lock = 0;
    }
    if (!(input & TR5_LOOK)) {
        p->head_pitch = p->torso_pitch = (int16_t)((g->arms[0].pitch + g->arms[1].pitch) / 4);
        p->head_yaw = p->torso_yaw = (int16_t)((g->arms[0].yaw + g->arms[1].yaw) / 4);
    }
    tr5_small_weapon_meshes(p, (unsigned)g->events);
}
/* PC 5085b0, 38 bytes per weapon. */
const Tr5WeaponInfo *tr5_weapon_info(int type) {
    static const Tr5WeaponInfo info[] = {
        {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {{-10920, 10920, -10920, 10920, -30940, 10920, -14560, 14560, -10920, 30940, -14560, 14560},
         1820,
         1456,
         650,
         8192,
         1,
         9,
         3,
         0,
         8},
        {{-10920, 10920, -10920, 10920, -1820, 1820, -14560, 14560, 0, 0, 0, 0},
         1820,
         728,
         650,
         8192,
         21,
         16,
         3,
         0,
         121},
        {{-10920, 10920, -10920, 10920, -30940, 10920, -14560, 14560, -10920, 30940, -14560, 14560},
         1820,
         1456,
         650,
         8192,
         1,
         3,
         3,
         0,
         43},
    };
    return &info[(unsigned)type < 4 ? type : 0];
}
/* Root AimWeapon 453490: signed-word targets, inclusive snap interval. */
void tr5_weapon_aim(Tr5WeaponArm *arm, int16_t speed, int16_t pitch, int16_t yaw) {
    if (!arm->lock)
        pitch = yaw = 0;
    if (arm->pitch >= pitch - speed && arm->pitch <= pitch + speed)
        arm->pitch = pitch;
    else
        arm->pitch = (int16_t)(arm->pitch + (arm->pitch < pitch ? speed : -speed));
    if (arm->yaw >= yaw - speed && arm->yaw <= yaw + speed)
        arm->yaw = yaw;
    else
        arm->yaw = (int16_t)(arm->yaw + (arm->yaw < yaw ? speed : -speed));
    arm->roll = 0;
}
/* Ready-weapon aiming portion of 44ffc0, after target selection and before
   firing. Camera type 2 preserves head look while the torso follows the arms. */
void tr5_small_weapon_aim_pose(Tr5Player *p, int16_t speed, int16_t pitch, int16_t yaw, int camera_type) {
    Tr5WeaponArm *a = &p->weapon.arms[0], *b = &p->weapon.arms[1];
    tr5_weapon_aim(a, speed, pitch, yaw);
    tr5_weapon_aim(b, speed, pitch, yaw);
    if (!a->lock && !b->lock)
        return;
    int pt, yw;
    if (a->lock && b->lock) {
        pt = (a->pitch + b->pitch) / 4;
        yw = (a->yaw + b->yaw) / 4;
    } else {
        Tr5WeaponArm *arm = a->lock ? a : b;
        pt = arm->pitch / 2;
        yw = arm->yaw / 2;
    }
    p->torso_pitch = (int16_t)pt;
    p->torso_yaw = (int16_t)yw;
    if (camera_type != 2) {
        p->head_pitch = (int16_t)pt;
        p->head_yaw = (int16_t)yw;
    }
}
static void small_weapon_fire(const Tr5Motion *w, Tr5Player *p, unsigned input, Tr5WeaponFire fire,
                              void *context, void (*emit)(void *, int), void *effects) {
    struct Tr5Equipment *g = &p->weapon;
    if (g->type < 1 || g->type > 3)
        return;
    const Tr5WeaponInfo *info = tr5_weapon_info(g->type);
    const int16_t *t = w->objects->script.gun_frames[g->type];
    int first_shot = 0;
    g->shells = 0;
    for (int k = 1; k >= 0; k--) {
        Tr5WeaponArm *a = &g->arms[k];
        int frame = a->frame, stop = 0;
        if (!a->lock && (!(input & TR5_ACTION) || g->target)) {
            if (frame >= t[4])
                frame = t[1];
            else if (frame > 0 && frame <= t[1])
                frame--;
            stop = 1;
        } else if (frame >= 0 && frame < t[1])
            frame++;
        else if (frame == t[1]) {
            if (input & TR5_ACTION) {
                if (!(k == 1 && g->type == 2) && fire &&
                    fire(context, g->type, g->target, (int16_t)(p->yaw + a->yaw), a->pitch)) {
                    int effect_arm = g->type == 2 ? 1 : k;
                    g->smoke[effect_arm] = 28;
                    g->smoke_type = g->type;
                    if (g->type != 2) {
                        g->shells |= 1 << k;
                        if (emit)
                            emit(effects, k);
                    }
                    g->arms[effect_arm].flash = info->flash;
                    if (!first_shot) {
                        weapon_sound(p, 105);
                        weapon_sound(p, info->sound);
                    }
                    if (k == 1)
                        first_shot = 1;
                    if (g->type == 3)
                        g->sound_flags[k] = 1;
                    g->shots++;
                }
                frame = t[4];
            } else
                stop = 1;
        } else if (frame >= t[4]) {
            if (g->type == 3) {
                weapon_sound(p, info->sound);
                g->sound_flags[k] = 1;
            }
            frame = (int16_t)(frame + 1);
            if (frame == t[4] + info->recoil)
                frame = t[1];
        }
        if (stop && g->sound_flags[k]) {
            weapon_sound(p, info->sound + 1);
            g->sound_flags[k] = 0;
        }
        small_arm_frame(w, g, a, frame);
    }
}

void tr5_small_weapon_fire(const Tr5Motion *w, Tr5Player *p, unsigned input, Tr5WeaponFire fire,
                           void *context) {
    small_weapon_fire(w, p, input, fire, context, NULL, NULL);
}

/* Root 452430, with 44ffc0 pistol/Uzi and 44dcc0 revolver ready paths. */
int tr5_small_weapon_tick(const Tr5Motion *w, Tr5Player *p, unsigned input, Tr5WeaponContext *c,
                          Tr5WeaponFire fire, void *context) {
    struct Tr5Equipment *g = &p->weapon;
    if (g->type < 0 || g->type > 3 || g->requested < 0 || g->requested > 3 || g->last < 0 || g->last > 3 ||
        (input & 0x80000u))
        return 0;
    for (int k = 0; k < 2; k++)
        if (g->arms[k].flash > 0)
            g->arms[k].flash--;
    if (p->health <= 0) {
        p->gun_status = 0;
        return 1;
    }
    if (p->gun_status == 0) {
        if (input & TR5_DRAW)
            g->requested = g->last;
        if ((input & TR5_DRAW) || g->requested != g->type) {
            const Tr5WeaponInfo *info = tr5_weapon_info(g->type);
            if (!p->water_status || (p->water_status == 4 && p->water_surface_distance > -info->height)) {
                g->type = g->requested;
                g->target = 0;
                for (int k = 0; k < 2; k++) {
                    Tr5WeaponArm *a = &g->arms[k];
                    a->frame = a->lock = a->pitch = a->yaw = a->roll = a->flash = 0;
                }
                p->gun_status = 2;
            } else {
                g->last = g->requested;
                g->type = g->requested;
            }
        }
    } else if (p->gun_status == 4) {
        const Tr5WeaponInfo *info = tr5_weapon_info(g->type);
        if ((input & TR5_DRAW) || g->requested != g->type ||
            (p->water_status && (p->water_status != 4 || p->water_surface_distance < -info->height)))
            p->gun_status = 3;
    }
    if (p->gun_status == 2) {
        if (g->type)
            g->last = g->type;
        if (!g->type) {
            p->gun_status = 0;
            return 1;
        }
        if (c->camera_type != 4 && c->camera_type != 2 && c->camera_type != 5)
            c->camera_type = 3;
        tr5_small_weapon_draw(w, p);
        return 1;
    }
    if (p->gun_status == 3) {
        tr5_small_weapon_holster(w, p, input);
        return 1;
    }
    if (p->gun_status != 4)
        return 1;
    if (c->camera_type != 4 && c->camera_type != 2 && c->camera_type != 5)
        c->camera_type = 3;
    if ((input & TR5_ACTION) && !g->ammo[g->type]) {
        g->requested = g->owns_pistols ? 1 : 0;
        return 1;
    }
    if (g->type < 1 || g->type > 3)
        return 0;
    const Tr5WeaponInfo *info = tr5_weapon_info(g->type);
    tr5_weapon_acquire(w, p, c->slots, info->limits, info->range, c->automatic, (input & 0x80000000u) != 0,
                       c->disabled, c->muzzle_y);
    if (input & TR5_ACTION) {
        const Tr5Player *target = g->target > 0 && (unsigned)(g->target - 1) < w->objects->nitems
                                      ? &w->objects->items[g->target - 1].pose
                                      : NULL;
        tr5_weapon_target_lock(w, p, target, c->muzzle_y, info->limits);
    }
    if (g->type == 2) {
        Tr5WeaponArm *arm = &g->arms[0];
        tr5_weapon_aim(arm, info->aim_speed, g->target_pitch, g->target_yaw);
        if (arm->lock) {
            p->torso_pitch = arm->pitch;
            p->torso_yaw = arm->yaw;
            if (c->aim_camera_type != 2 && !c->disabled)
                p->head_pitch = p->head_yaw = 0;
        }
    } else
        tr5_small_weapon_aim_pose(p, info->aim_speed, g->target_pitch, g->target_yaw, c->aim_camera_type);
    tr5_small_weapon_fire(w, p, input, fire, context);
    return 1;
}
