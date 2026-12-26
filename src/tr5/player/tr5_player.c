#include "tr5_player_internal.h"
#include "tr5_combat.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

int tr5_random_control(Tr5Motion *w) {
    w->control_rng = w->control_rng * UINT32_C(0x41c64e6d) + UINT32_C(0x3039);
    return (w->control_rng >> 10) & 32767;
}
int tr5_sin(const Tr5Motion *w, int a) { return w->trig[((uint16_t)a >> 3) & 0x1ffe] * 4; }
int tr5_cos(const Tr5Motion *w, int a) { return w->trig[(((uint16_t)a >> 3) & 0x1ffe) + 1] * 4; }
void tr5_set_animation(const Tr5Motion *w, Tr5Player *p, int a) {
    if (a < 0 || (uint32_t)a >= w->na)
        return;
    p->animation = (int16_t)a;
    p->frame = w->animations[a].base;
    p->state = w->animations[a].state;
    p->goal = p->state;
}
void tr5_reset(const Tr5Motion *w, Tr5Player *p) {
    if (w->hang_corner)
        w->hang_corner[0] = w->hang_corner[1] = 0;
    memset(p, 0, sizeof *p);
    p->selected_inventory = p->inventory_request = p->interaction = -1;
    p->x = w->start[0];
    p->y = w->start[1];
    p->z = w->start[2];
    p->yaw = p->move_angle = (int16_t)w->start[3];
    p->health = 1000;
    p->air = 1800;
    p->room = (int16_t)w->start[4];
    tr5_set_animation(w, p, 11);
}
int tr5_anim_speed(const Tr5Animation *a, int frame) {
    return (int32_t)((uint32_t)a->velocity + (uint32_t)a->acceleration * (uint32_t)(frame - a->base)) >> 16;
}
/* GetChange 0x415890 is common to AnimateItem and AnimateLara. */
const Tr5Animation *tr5_advance_frame(const Tr5Motion *w, Tr5Player *p) {
    if (p->animation < 0 || (uint32_t)p->animation >= w->na)
        return NULL;
    const Tr5Animation *a = &w->animations[p->animation];
    p->frame = (int16_t)(p->frame + 1);
    if (p->state != p->goal)
        for (int j = 0; j < a->num_states; j++) {
            int si = a->states + j;
            if (si < 0 || (uint32_t)si >= w->ns)
                break;
            const int16_t *s = w->states + si * 3;
            if (s[0] != p->goal)
                continue;
            for (int k = 0; k < s[1]; k++) {
                int di = s[2] + k;
                if (di < 0 || (uint32_t)di >= w->nd)
                    break;
                const int16_t *d = w->dispatches + di * 4;
                if (p->frame < d[0] || p->frame > d[1])
                    continue;
                if (d[2] < 0 || (uint32_t)d[2] >= w->na)
                    return NULL;
                p->animation = d[2];
                p->frame = d[3];
                a = &w->animations[p->animation];
                p->state = a->state;
                return a;
            }
            break;
        }
    return a;
}
/* AnimateLara 0x4563f0 and GetChange 0x415890. Sound/effect dispatch is not yet implemented. */
void tr5_animate(const Tr5Motion *w, Tr5Player *p) {
    const Tr5Animation *a = tr5_advance_frame(w, p);
    if (!a)
        return;
    if (p->frame > a->end) {
        unsigned ci = (uint16_t)a->commands;
        for (int j = 0; j < a->num_commands && ci < w->nc; j++) {
            int command = w->commands[ci++], n = command == 1                                   ? 3
                                                 : command == 2 || command == 5 || command == 6 ? 2
                                                                                                : 0;
            if (ci + (unsigned)n > w->nc)
                return;
            if (command == 1) {
                int x = w->commands[ci], y = w->commands[ci + 1], z = w->commands[ci + 2];
                int sn = tr5_sin(w, p->yaw), cs = tr5_cos(w, p->yaw);
                p->x += (int32_t)((uint32_t)(x * cs) + (uint32_t)(z * sn)) >> 14;
                p->z += (int32_t)((uint32_t)(z * cs) - (uint32_t)(x * sn)) >> 14;
                p->y += y;
            } else if (command == 2) {
                p->fall = p->fall_override ? p->fall_override : w->commands[ci];
                p->fall_override = 0;
                p->speed = w->commands[ci + 1];
                p->gravity = 1;
            } else if (command == 3)
                p->gun_status = 0;
            ci += (unsigned)n;
        }
        if (a->next < 0 || (uint32_t)a->next >= w->na)
            return;
        p->animation = a->next;
        p->frame = a->next_frame;
        a = &w->animations[p->animation];
        p->state = a->state;
    }
    /* Root 45658a: animation sound flags select dry/wet using the surface
       distance recorded before this tick's water transition. */
    unsigned sound_ci = (uint16_t)a->commands;
    for (int j = 0; j < a->num_commands && sound_ci < w->nc; j++) {
        int cmd = w->commands[sound_ci++], n = cmd == 1 ? 3 : cmd == 2 || cmd == 5 || cmd == 6 ? 2 : 0;
        if (sound_ci + (unsigned)n > w->nc)
            break;
        if (cmd == 5 && w->commands[sound_ci] == p->frame) {
            unsigned sound = (uint16_t)w->commands[sound_ci + 1], flags = sound & 0xc000;
            int wet = p->water_surface_distance < 0 && p->water_surface_distance != TR5_NO_HEIGHT;
            if ((!flags || (flags == 0x4000 && !wet) || (flags == 0x8000 && wet)) && p->nsounds < 16)
                p->sounds[p->nsounds++] = sound & 0x3fff;
        }
        sound_ci += (unsigned)n;
    }
    if (p->gravity) {
        p->speed = (int16_t)(p->speed - tr5_anim_speed(a, p->frame - 1) + tr5_anim_speed(a, p->frame));
        p->fall = (int16_t)(p->fall + (p->fall >= 128 ? 1 : 6));
        p->y += p->fall;
    } else
        p->speed = (int16_t)tr5_anim_speed(a, p->frame);
    if (!p->moving) {
        p->x += mul_shift(tr5_sin(w, p->move_angle), p->speed, 14);
        p->z += mul_shift(tr5_cos(w, p->move_angle), p->speed, 14);
        int side = (int32_t)((uint32_t)a->lateral +
                             (uint32_t)a->lateral_acceleration * (uint32_t)(p->frame - a->base)) >>
                   16;
        p->x += mul_shift(tr5_sin(w, p->move_angle + 16384), side, 14);
        p->z += mul_shift(tr5_cos(w, p->move_angle + 16384), side, 14);
    }
    unsigned effect_ci = (uint16_t)a->commands;
    for (int j = 0; j < a->num_commands && effect_ci < w->nc; j++) {
        int cmd = w->commands[effect_ci++], n = cmd == 1 ? 3 : cmd == 2 || cmd == 5 || cmd == 6 ? 2 : 0;
        if (effect_ci + (unsigned)n > w->nc)
            break;
        if (cmd == 6 && w->commands[effect_ci] == p->frame) {
            int effect = w->commands[effect_ci + 1] & 0x3fff;
            if (effect == 0)
                p->yaw = (int16_t)(p->yaw + 32768);
            /* FreeHands, root EXE 0x433440: climbing releases its action lock at
               this animation event, allowing another grab, vault or interaction. */
            else if (effect == 12)
                p->gun_status = 0;
        }
        effect_ci += (unsigned)n;
    }
}
/* PC 4436f0. Check the drop and headroom separately, then trace from
   the crawl pose through the lip without damaging scenery. */
static int crawl_drop_clear(const Tr5Motion *w, const Tr5Player *p) {
    Tr5Query floor = tr5_ahead_query(w, p, p->yaw, 768, 762);
    Tr5Query roof = tr5_ahead_query(w, p, p->yaw, 768, 512);
    if (!floor.valid || floor.floor - p->y < 512 || !roof.valid || roof.ceiling > p->y - 512)
        return 0;
    Tr5Point a = {p->x, p->y - 96, p->z, p->room};
    Tr5Point b = {p->x + mul_shift(tr5_sin(w, p->yaw), 768, 14), p->y + 64,
                  p->z + mul_shift(tr5_cos(w, p->yaw), 768, 14), p->room};
    Tr5LosRooms path = {0};
    return tr5_weapon_los(w, a, &b, &path) && !tr5_nearest_static(w, a, b, &path, 2);
}

/* Additional dry, unarmed controls from the supplied executable. */
Tr5Query tr5_ahead_query(const Tr5Motion *w, const Tr5Player *p, int angle, int distance, int height) {
    return tr5_query(w, p->room, p->x + mul_shift(tr5_sin(w, angle), distance, 14), p->y - height,
                     p->z + mul_shift(tr5_cos(w, angle), distance, 14));
}
void tr5_turn_control(Tr5Player *p, unsigned input, int limit) {
    if (input & TR5_LEFT) {
        p->turn = (int16_t)(p->turn - 409);
        if (p->turn < -limit)
            p->turn = (int16_t)-limit;
    } else if (input & TR5_RIGHT) {
        p->turn = (int16_t)(p->turn + 409);
        if (p->turn > limit)
            p->turn = (int16_t)limit;
    }
}
static int extra_control(const Tr5Motion *w, Tr5Player *p, unsigned input) {
    int mode = p->state;
    if (mode >= 107 && mode <= 110) { /* Root 44a980 and its four state wrappers. */
        int angle = (mode == 107 || mode == 110) ? 16384 : -16384;
        if (p->health <= 0) {
            tr5_set_animation(w, p, 34);
            p->goal = p->state = 3;
            p->gravity = 1;
            p->y += 256;
            p->speed = 2;
            p->fall = 1;
            p->gun_status = 0;
            p->yaw = (int16_t)(p->yaw + angle / 2);
            return 1;
        }
        int finish = mode == 107 ? 356 : mode == 108 ? 358 : mode == 109 ? 360 : 362;
        if (p->animation == finish || p->animation == finish + 8) {
            tr5_set_animation(w, p, 96);
            p->frame += 21;
            p->x = w->hang_corner[0];
            p->z = w->hang_corner[1];
            p->yaw = (int16_t)(p->yaw + angle);
        }
        return 1;
    }
    if (mode == 65) {
        if (p->health <= 0) {
            p->goal = 2;
            return 1;
        }
        tr5_turn_control(p, input, 1456);
        if (input & TR5_LEFT)
            p->roll = (int16_t)clamp(p->roll - 273, -2002, 2002);
        else if (input & TR5_RIGHT)
            p->roll = (int16_t)clamp(p->roll + 273, -2002, 2002);
        p->goal = (int16_t)((input & TR5_FORWARD) ? (p->water_status ? 65 : 1) : 2);
        return 1;
    }
    if (mode == 89 || mode == 93 || mode == 94 || mode == 97 || mode == 117) {
        if (p->frame == w->animations[p->animation].end - 1)
            p->gun_status = 0;
        return 1;
    }
    if (mode == 1) {
        if (input & TR5_ROLL) {
            tr5_set_animation(w, p, 146);
            p->frame += 2;
            p->goal = 2;
            return 1;
        }
        if (input & TR5_CROUCH) {
            p->goal = 71;
            return 1;
        }
    }
    if (mode == 2) {
        if ((input & (TR5_FORWARD | TR5_ACTION)) == (TR5_FORWARD | TR5_ACTION) &&
            tr5_vault_control(w, p, input))
            return 1;
        if ((input & TR5_ROLL) && p->water_status != 4) {
            tr5_set_animation(w, p, 146);
            p->frame += 2;
            p->goal = 2;
            return 1;
        }
        if ((input & TR5_CROUCH) && p->water_status != 4) {
            p->goal = 71;
            return 1;
        }
        if (p->water_status == 4 && (input & TR5_FORWARD)) {
            Tr5Query q = tr5_ahead_query(w, p, p->yaw, 104, 762);
            if (q.floor - p->y > -383 && q.floor - p->y < 383) {
                p->goal = 65;
                tr5_turn_control(p, input, 1456);
            }
            return 1;
        }
        if (!(input & (TR5_FORWARD | TR5_JUMP)) && (input & TR5_BACK)) {
            p->goal = 2;
            Tr5Query q = tr5_ahead_query(w, p, p->yaw + 32768, 104, 762);
            int floor = q.floor - p->y;
            if (input & TR5_WALK) {
                if (floor > -383 && floor < 383 && q.type != 2) {
                    p->goal = 16;
                    tr5_turn_control(p, input, 728);
                }
            } else if (floor > -383)
                p->goal = 5;
            return 1;
        }
        if (!(input & (TR5_FORWARD | TR5_BACK | TR5_JUMP)) && (input & (TR5_STEP_LEFT | TR5_STEP_RIGHT))) {
            int left = (input & TR5_STEP_LEFT) != 0;
            Tr5Query q = tr5_ahead_query(w, p, p->yaw + (left ? -16384 : 16384), 116, 762);
            int floor = q.floor - p->y;
            p->goal =
                floor > -128 && floor < 128 && q.type != 2 && q.ceiling <= p->y - 762 ? (left ? 22 : 21) : 2;
            return 1;
        }
    }
    if (mode == 5 || mode == 16 || mode == 21 || mode == 22) {
        if (mode == 5)
            p->goal = 2;
        else if (mode == 16)
            p->goal = (input & TR5_BACK) && (input & TR5_WALK) ? 16 : 2;
        else if (!(input & (mode == 21 ? TR5_STEP_RIGHT : TR5_STEP_LEFT)))
            p->goal = 2;
        tr5_turn_control(p, input, mode == 5 ? 1092 : 728);
        return 1;
    }
    if (mode == 71 || mode == 72) {
        if ((input & 3) && ((input & TR5_CROUCH) || p->low_clearance) && !p->gun_status &&
            (p->animation == 222 || p->animation == 245))
            p->goal = 80;
        return 1;
    }
    if (mode == 80) {
        if ((input & TR5_JUMP) && p->health > 0 && w->na > 421 && crawl_drop_clear(w, p)) {
            tr5_animation_only(w, p, 421);
            p->state = p->goal = 89;
        }
        if (p->animation == 258)
            p->gun_status = 1;
        return 1;
    } /* root 0x443852 */
    if (mode == 11) {
        if (p->fall > 131)
            p->goal = 9;
        return 1;
    }
    if (mode == 29) { /* Root 44b270: reach can override even the fast-fall goal. */
        if (p->fall > 131)
            p->goal = 9;
        if ((input & TR5_ACTION) && !p->gun_status)
            p->goal = 11;
        return 1;
    }
    if (mode == 25) {
        if (p->fall > 131)
            p->goal = 9;
        return 1;
    }
    if (mode >= 56 && mode <= 61) {
        p->move_angle = p->yaw;
        if (mode == 56) {
            if (!tr5_ladder_face(w, p))
                input &= ~(TR5_LEFT | TR5_RIGHT | TR5_STEP_LEFT | TR5_STEP_RIGHT);
            if (input & (TR5_LEFT | TR5_STEP_LEFT))
                p->goal = 58;
            else if (input & (TR5_RIGHT | TR5_STEP_RIGHT))
                p->goal = 60;
            else if ((input & TR5_JUMP) && p->animation == 164) {
                p->move_angle = (int16_t)(p->yaw + 32768);
                p->goal = 25;
                p->gun_status = 0;
            }
        }
        if (mode == 58 || mode == 60) {
            if (!(input & (mode == 58 ? (TR5_LEFT | TR5_STEP_LEFT) : (TR5_RIGHT | TR5_STEP_RIGHT))))
                p->goal = 56;
        }
        if (p->goal == 58 || p->goal == 60)
            p->move_angle = (int16_t)(p->yaw + (p->goal == 58 ? -16384 : 16384));
        return 1;
    }
    if (mode == 10)
        return 1;
    if (mode == 30 || mode == 31) {
        if (!(input & (mode == 30 ? (TR5_LEFT | TR5_STEP_LEFT) : (TR5_RIGHT | TR5_STEP_RIGHT))))
            p->goal = 10;
        return 1;
    }
    if (mode == 81 || mode == 86) {
        if (!(input & (mode == 81 ? TR5_FORWARD : TR5_BACK)) ||
            (mode == 81 && !(input & TR5_CROUCH) && !p->low_clearance))
            p->goal = 80;
        else {
            unsigned steering = input;
            if (mode == 86)
                steering = (input & ~12u) | ((input & TR5_LEFT) ? TR5_RIGHT : 0) |
                           ((input & TR5_RIGHT) ? TR5_LEFT : 0);
            tr5_turn_control(p, steering, 546);
        }
        return 1;
    }
    if (mode == 84 || mode == 85 || mode == 105 || mode == 106) {
        int left = mode == 84 || mode == 105;
        p->yaw = (int16_t)(p->yaw + (left ? -273 : 273));
        /* Both crouched turn controls test LEFT in the authority (0x443032/82). */
        if (mode >= 105) {
            if ((input & (TR5_CROUCH | TR5_LEFT)) != (TR5_CROUCH | TR5_LEFT) || p->health <= 0)
                p->goal = 71;
        } else if (!(input & (left ? TR5_LEFT : TR5_RIGHT)))
            p->goal = 80;
        return 1;
    }
    return 0;
}
/* Ground run/walk turning constants from 0x449260/0x449330. Stop/jump
   selection and collision response currently cover the opening-area subset. */
void tr5_control_ground(const Tr5Motion *w, Tr5Player *p, unsigned input) {
    int mode = p->state;
    if ((mode >= 119 && mode <= 125) || mode == 127)
        return;
    /* Root health gates precede roll/crouch/turn input. */
    if (p->health <= 0) {
        if (mode == 1 || mode == 2) {
            p->goal = 8;
            return;
        }
        if (mode == 0 || mode == 6 || mode == 7) {
            p->goal = 2;
            return;
        }
    }
    if (mode == 8)
        return;
    if (extra_control(w, p, input))
        return;
    if (mode == 24) {
        if ((input & TR5_JUMP) && !(input & TR5_BACK))
            p->goal = 3;
        return;
    }
    if (mode == 32) {
        if ((input & TR5_JUMP) && !(input & TR5_FORWARD))
            p->goal = 25;
        return;
    }
    if (mode == 3) {
        if (p->goal == 52 || p->goal == 11)
            p->goal = 3;
        if ((input & TR5_ACTION) && !p->gun_status)
            p->goal = 11;
        if (p->goal != 8 && p->goal != 2 && p->goal != 1 && p->fall > 131)
            p->goal = 9;
        if (input & TR5_LEFT) {
            p->turn = (int16_t)(p->turn - 409);
            if (p->turn < -546)
                p->turn = -546;
        } else if (input & TR5_RIGHT) {
            p->turn = (int16_t)(p->turn + 409);
            if (p->turn > 546)
                p->turn = 546;
        }
        return;
    }
    if (mode == 28) {
        if (p->fall > 131)
            p->goal = 9;
        return;
    }
    if (mode == 9) {
        p->speed = (int16_t)(p->speed * 95 / 100);
        return;
    }
    if (mode == 6 || mode == 7) {
        int direction = mode == 6 ? 1 : -1;
        p->turn = (int16_t)(p->turn + direction * 409);
        if (direction * p->turn > 728) {
            if (input & TR5_WALK)
                p->turn = (int16_t)(direction * 728);
            else
                p->goal = 20;
        }
        if (input & TR5_FORWARD)
            p->goal = (input & TR5_WALK) ? 0 : 1;
        else if (!(input & (direction == 1 ? TR5_RIGHT : TR5_LEFT)))
            p->goal = 2;
        return;
    }
    if (mode == 20) {
        int left = p->turn < 0;
        p->turn = (int16_t)(left ? -1456 : 1456);
        if (!(input & (left ? TR5_LEFT : TR5_RIGHT)))
            p->goal = 2;
        return;
    }
    if (mode == 2) {
        p->goal = (input & TR5_LEFT) ? 7 : (input & TR5_RIGHT) ? 6 : 2;
        if (input & TR5_JUMP) {
            p->goal = 15;
            return;
        }
        if (!(input & TR5_FORWARD))
            return;
        int x = p->x + mul_shift(tr5_sin(w, p->yaw), 104, 14),
            z = p->z + mul_shift(tr5_cos(w, p->yaw), 104, 14);
        Tr5Query ahead = tr5_query(w, p->room, x, p->y - 762, z);
        if (!ahead.valid || ahead.ceiling > p->y - 762 || ahead.floor < p->y - 256 ||
            ((ahead.type == 2 || ahead.type == 3) && ahead.floor < p->y)) {
            p->goal = 2;
            return;
        }
        mode = (input & TR5_WALK) ? 0 : 1;
    }
    if (mode == 26 || mode == 27) {
        if (p->fall > 131)
            p->goal = 9;
        else if ((input & (mode == 27 ? TR5_RIGHT : TR5_LEFT)) && p->goal != 2)
            p->goal = 68;
        return;
    }
    if (mode == 15) {
        /* PC 44acc0. Try each requested direction in order. */
        static const int buttons[] = {TR5_FORWARD, TR5_LEFT, TR5_RIGHT, TR5_BACK};
        static const int angles[] = {0, -16384, 16384, 32768};
        static const int goals[] = {3, 27, 26, 25};
        for (int j = 0; j < 4 && p->water_status != 4; ++j) {
            if (!(input & buttons[j]))
                continue;
            int16_t yaw = (int16_t)(p->yaw + angles[j]);
            Tr5Query q = tr5_query(w, p->room, p->x + mul_shift(tr5_sin(w, yaw), 256, 14), p->y - 762,
                                   p->z + mul_shift(tr5_cos(w, yaw), 256, 14));
            if (q.floor - p->y >= -384) {
                p->goal = goals[j];
                p->move_angle = yaw;
                break;
            }
        }
        if (p->fall > 131)
            p->goal = 9;
        return;
    }
    if (mode != 0 && mode != 1)
        return;
    int limit = mode == 1 ? 1456 : 728;
    if (input & TR5_LEFT) {
        p->turn = (int16_t)(p->turn - 409);
        if (p->turn < -limit)
            p->turn = (int16_t)-limit;
        if (mode == 1) {
            p->roll = (int16_t)(p->roll - 273);
            if (p->roll < -2002)
                p->roll = -2002;
        }
    } else if (input & TR5_RIGHT) {
        p->turn = (int16_t)(p->turn + 409);
        if (p->turn > limit)
            p->turn = (int16_t)limit;
        if (mode == 1) {
            p->roll = (int16_t)(p->roll + 273);
            if (p->roll > 2002)
                p->roll = 2002;
        }
    }
    if (mode == 1) {
        if (p->animation == 6)
            p->run_jump = 0;
        else if (p->animation != 0 || p->frame == 4)
            p->run_jump = 1;
    }
    {
        p->goal = (input & TR5_FORWARD) ? ((input & TR5_WALK) ? 0 : 1) : 2;
        if ((input & TR5_JUMP) && !p->gravity && mode == 1 && p->run_jump)
            p->goal = 3;
    }
}
/* Root 0x498596..0x498634: preserve the constant, signed-word conversions,
   signed integer square-root comparison and angle-table quantization exactly. */
int tr5_joint_bend(const Tr5Motion *w, int joint, const int a[3], const int b[3]) {
    uint32_t dot = 0;
    for (int k = 0; k < 3; k++)
        dot += (uint32_t)a[k] * (uint32_t)b[k];
    int c = (int16_t)((int32_t)dot >> 14);
    uint32_t square = 0x1000000u - (uint32_t)(c * c);
    int s = (int32_t)square < 0 ? 0 : (int16_t)(unsigned)sqrt((double)square);
    int angle = tr5_angle(w, c, s);
    if (joint == 2 || joint == 5)
        angle = -angle;
    return -(int)(int16_t)angle >> 1;
}

/* Keyboard look: root 0x44d220/310/440. Weapon lock and binoculars absent. */
unsigned tr5_look_input(Tr5Player *p, unsigned input) {
    p->looking = (input & TR5_LOOK) != 0;
    if (p->looking) {
        if (input & TR5_LEFT) {
            input -= TR5_LEFT;
            if (p->head_yaw > -8008)
                p->head_yaw -= 364;
        } else if (input & TR5_RIGHT) {
            input -= TR5_RIGHT;
            if (p->head_yaw < 8008)
                p->head_yaw += 364;
        }
        if (!p->gun_status)
            p->torso_yaw = p->head_yaw;
        int s = p->state;
        if (s == 2 || s == 10 || s == 71 || s == 72 || s == 80 || s == 81 || s == 86) {
            if (input & TR5_FORWARD) {
                input -= TR5_FORWARD;
                if (p->head_pitch > -6370)
                    p->head_pitch -= 364;
            } else if (input & TR5_BACK) {
                input -= TR5_BACK;
                if (p->head_pitch < 5460)
                    p->head_pitch += 364;
            }
            if (!p->gun_status)
                p->torso_pitch = p->head_pitch;
        }
    } else {
        p->head_yaw = (int16_t)(abs(p->head_yaw) < 364 ? 0 : p->head_yaw - p->head_yaw / 8);
        p->head_pitch = (int16_t)(abs(p->head_pitch) < 364 ? 0 : p->head_pitch - p->head_pitch / 8);
        if (!p->gun_status || !p->head_yaw)
            p->torso_yaw = p->head_yaw;
        if (!p->gun_status || !p->head_pitch)
            p->torso_pitch = p->head_pitch;
    }
    return input;
}
void tr5_tick(Tr5Motion *w, Tr5Player *p, unsigned input) {
    tr5_water_transition(w, p);
    if (p->health <= 0)
        p->health = -1;
    if (p->water_status == 1 || p->water_status == 2) {
        if (p->water_status == 1) {
            if (!p->suit.active)
                p->nsounds = 0;
            if (p->suit.active)
                tr5_suit_air(p);
            else if (p->health >= 0 && --p->air < 0) {
                p->air = -1;
                p->health -= 5;
            }
        } else if (p->health >= 0)
            p->air = (int16_t)clamp(p->air + 10, 0, 1800);
        if (p->water_status == 1)
            tr5_underwater_tick(w, p, input);
        else
            tr5_surface_tick(w, p, input);
        return;
    }
    p->air = 1800;
    input = tr5_look_input(p, input);
    Tr5Player old = *p;
    p->blocked = 0;
    p->nsounds = 0;
    tr5_control_ground(w, p, input);
    if (old.state >= 107 && old.state <= 110 && p->state == 10) {
        old.x = p->x;
        old.z = p->z;
    }
    p->roll = (int16_t)(p->roll > 182 ? p->roll - 182 : p->roll < -182 ? p->roll + 182 : 0);
    p->turn = (int16_t)(p->turn > 364 ? p->turn - 364 : p->turn < -364 ? p->turn + 364 : 0);
    p->yaw = (int16_t)(p->yaw + p->turn);
    /* The vault control clears collision flag 0x10 before animation. */
    tr5_animate(w, p);
    if (p->health > 0 && old.state != 19 && old.state != 54 && old.state != 87 && old.state != 88 &&
        old.state != 89 && old.state != 94 && !(old.state >= 107 && old.state <= 110) && old.state != 120 && old.state != 124 &&
        old.state != 125 && old.state != 126 && old.state != 127)
        tr5_static_collisions(w, p, &old);
    tr5_player_collision(w, p, &old, input);
    Tr5Query q = tr5_query(w, p->room, p->x, p->y - 381, p->z);
    if (q.valid)
        p->room = (int16_t)q.room;
    p->ticks++;
}
