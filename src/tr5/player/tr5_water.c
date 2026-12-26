#include "tr5_player_internal.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

/* TR4 candidate checked against root TR5: height 415da0, depth 4596d0, controls 457b10..458faa.
   Coordinates use the original Y-down convention and quarter-speed swimming. */
int tr5_water_height(const Tr5Motion *w, int room, int x, int z) {
    const Tr5Sector *s = NULL;
    int index;
    for (uint32_t n = 0; n < w->nr; n++) {
        s = tr5_sector_at(w, room, x, z, 1, &index);
        if (!s)
            return TR5_NO_HEIGHT;
        int next = tr5_door(w, s);
        if (next == 255)
            break;
        room = next;
    }
    if (!s)
        return TR5_NO_HEIGHT;
    int wet = !!(w->rooms[room].flags & 1);
    for (uint32_t n = 0; n < w->nr; n++) {
        int next = wet ? s->sky : s->pit;
        if (next == 255 || tr5_triangle_portal(w, s, x, z, wet) == 1)
            return wet ? w->rooms[room].top : TR5_NO_HEIGHT;
        if (next < 0 || (uint32_t)next >= w->nr)
            return TR5_NO_HEIGHT;
        if (!!(w->rooms[next].flags & 1) != wet)
            return wet ? w->rooms[next].bottom : w->rooms[next].top;
        room = next;
        s = tr5_sector_at(w, room, x, z, 0, &index);
        if (!s)
            return TR5_NO_HEIGHT;
    }
    return TR5_NO_HEIGHT;
}
/* Root GetWaterDepth 4596d0 uses the boundary sector height, not room bounds. */
int tr5_water_depth(const Tr5Motion *w, int room, int x, int y, int z) {
    const Tr5Sector *s = NULL;
    int index, initial = room;
    for (uint32_t n = 0; n < w->nr; n++) {
        s = tr5_sector_at(w, room, x, z, 1, &index);
        if (!s)
            return TR5_NO_HEIGHT;
        int next = tr5_door(w, s);
        if (next == 255)
            break;
        room = next;
        initial = room;
    }
    if (!s)
        return TR5_NO_HEIGHT;
    int wet = !!(w->rooms[room].flags & 1);
    for (uint32_t n = 0; n < w->nr; n++) {
        int next = wet ? s->sky : s->pit;
        if (next == 255)
            return wet ? 32767 : TR5_NO_HEIGHT;
        if ((uint32_t)next >= w->nr)
            return TR5_NO_HEIGHT;
        if (!!(w->rooms[next].flags & 1) != wet) {
            Tr5Query q = tr5_query(w, initial, x, y, z);
            return q.floor - (wet ? s->ceiling : s->floor) * 256;
        }
        room = next;
        s = tr5_sector_at(w, room, x, z, 0, &index);
        if (!s)
            return TR5_NO_HEIGHT;
    }
    return TR5_NO_HEIGHT;
}
/* 456928 starts a submerged player treading water. */
void tr5_start_dive(const Tr5Motion *w, Tr5Player *p) {
    p->suit.active = 1;
    p->water_status = 1;
    p->fall = 0;
    tr5_set_animation(w, p, 108);
}

/* PCTomb5 458c80, 4584c0. The pitch actuator keeps returning to neutral
   after release, but changes the swim angle only while commanded. */
static void suit_steer(Tr5Player *p, unsigned input) {
    if (p->y < 0x3700)
        p->suit.ballast += (0x3700 - p->y) >> 4;
    if ((input & TR5_FORWARD) && p->pitch > -15470)
        p->suit.demand = -8190;
    else if ((input & TR5_BACK) && p->pitch < 15470)
        p->suit.demand = 8190;
    else
        p->suit.demand = 0;
    int dir = input & TR5_LEFT ? -1 : input & TR5_RIGHT ? 1 : 0;
    p->turn = (int16_t)clamp(p->turn + dir * 136, -1092, 1092);
    p->roll += dir * 546;
}
static void suit_motion(Tr5Player *p) {
    int b = p->suit.ballast;
    if (b) {
        p->y += b >> 2;
        p->suit.ballast -= 1 + (b >> 4);
    }
    int angle = p->suit.pitch, target = p->suit.demand;
    if ((angle < 0 && target > 0) || (angle > 0 && target < 0))
        angle -= angle >> 2;
    p->suit.pitch = (int16_t)(angle + clamp(target - angle, -364, 364));
    if (target)
        p->pitch += clamp(p->suit.pitch >> 3, -364, 364);
    if ((p->fall || (p->suit.pitch >> 3) || p->turn) && p->nsounds < 16)
        p->sounds[p->nsounds++] = 209;
}

/* 455f83 and 47c966. Air loss starts after clip 40. The original
   accumulator rolls over strictly above 80, including at high stress. */
void tr5_suit_air(Tr5Player *p) {
    if (p->suit.leaking && p->health >= 0) {
        p->suit.air_fraction += p->suit.stress + 8;
        while (p->suit.air_fraction > 80) {
            p->suit.air_fraction -= 80;
            --p->air;
        }
        if (p->air < 0) {
            p->air = -1;
            if (p->suit.stress < 251)
                p->suit.stress += 4;
            p->health -= 5;
        }
    }
    if (p->suit.impact_delay)
        --p->suit.impact_delay;
    if (++p->suit.breath_clock >= p->suit.breath_delay) {
        int stress = p->suit.stress;
        int band = clamp(stress, 0, 127) & 112;
        p->suit.breath_clock = (int16_t)(-40 - (((128 - band) * 30) >> 7));
        if (stress) {
            p->suit.stress = (uint8_t)clamp(stress - (stress > 128 ? 16 : 4), 0, 255);
            p->suit.breath_delay = 0;
        } else if (p->suit.breath_delay < 16)
            p->suit.breath_delay += 2;
        if (p->health > 0 && p->nsounds < 16)
            p->sounds[p->nsounds++] = 246;
    }
}
static void swim_steer(Tr5Player *p, unsigned input) {
    if (input & TR5_FORWARD)
        p->pitch -= 364;
    else if (input & TR5_BACK)
        p->pitch += 364;
    tr5_turn_control(p, input, 1092);
    if (input & TR5_LEFT)
        p->roll -= 546;
    else if (input & TR5_RIGHT)
        p->roll += 546;
}
static unsigned swim_look(Tr5Player *p, unsigned input) {
    if (input & TR5_FORWARD) {
        input &= ~TR5_FORWARD;
        if (p->head_pitch > -6370)
            p->head_pitch -= 364;
    } else if (input & TR5_BACK) {
        input &= ~TR5_BACK;
        if (p->head_pitch < 5460)
            p->head_pitch += 364;
    }
    if (!p->gun_status)
        p->torso_pitch = p->head_pitch;
    return input;
}
void tr5_water_control(const Tr5Motion *w, Tr5Player *p, unsigned input) {
    int s = p->state;
    if (p->water_status == 1) {
        if (s == 35) {
            if (input & TR5_FORWARD)
                p->pitch -= 182;
            return;
        }
        if (s == 66) {
            p->fall = 0;
            return;
        }
        if (s == 44) {
            p->fall = (int16_t)(p->fall > 8 ? p->fall - 8 : 0);
            p->pitch = (int16_t)(p->pitch < -364 ? p->pitch + 364 : p->pitch > 364 ? p->pitch - 364 : 0);
            return;
        }
        if (s != 13 && s != 17 && s != 18)
            return;
        if (p->health <= 0) {
            p->goal = 44;
            return;
        }
        if (!p->suit.active && (input & TR5_ROLL)) {
            int goal = p->goal;
            tr5_set_animation(w, p, 203);
            p->goal = (int16_t)goal;
            return;
        }
        if (s == 13 && (input & TR5_LOOK))
            input = swim_look(p, input);
        if (p->suit.active)
            suit_steer(p, input);
        else
            swim_steer(p, input);
        if (s == 17) {
            p->fall = (int16_t)clamp(p->fall + 8, 0, 200);
            if (!(input & TR5_JUMP))
                p->goal = 18;
        } else {
            if (input & TR5_JUMP)
                p->goal = 17;
            p->fall = (int16_t)(p->fall > 6 ? p->fall - 6 : 0);
            if (s == 18 && p->fall <= 133)
                p->goal = 13;
            if (s == 13 && p->gun_status == 1)
                p->gun_status = 0;
        }
    } else {
        if (s == 33) {
            p->fall = (int16_t)(p->fall > 4 ? p->fall - 4 : 0);
            if (p->health <= 0) {
                p->goal = 44;
                return;
            }
            if (input & TR5_LOOK) {
                swim_look(p, input);
                return;
            }
            if (input & TR5_LEFT)
                p->yaw -= 728;
            else if (input & TR5_RIGHT)
                p->yaw += 728;
            if (input & TR5_FORWARD)
                p->goal = 34;
            else if (input & TR5_BACK)
                p->goal = 47;
            if (input & TR5_STEP_LEFT)
                p->goal = 48;
            else if (input & TR5_STEP_RIGHT)
                p->goal = 49;
            if (input & TR5_JUMP) {
                if (++p->dive_count == 10)
                    p->goal = 17;
            } else
                p->dive_count = 0;
        } else if (s == 34 || s == 47 || s == 48 || s == 49) {
            if (p->health <= 0) {
                p->goal = 44;
                return;
            }
            p->dive_count = 0;
            int turn = s == 34 ? 728 : 364;
            if (input & TR5_LEFT)
                p->yaw = (int16_t)(p->yaw - turn);
            else if (input & TR5_RIGHT)
                p->yaw = (int16_t)(p->yaw + turn);
            if (!(input & (s == 34   ? TR5_FORWARD
                           : s == 47 ? TR5_BACK
                           : s == 48 ? TR5_STEP_LEFT
                                     : TR5_STEP_RIGHT)) ||
                (s == 34 && (input & TR5_JUMP)))
                p->goal = 33;
            p->fall = (int16_t)clamp(p->fall + 8, 0, 60);
        }
    }
}
/* Root 458ff0: TR5 uses three heading probes and smaller deflection steps
   than the TR4 candidate. Collision feedback/hit sounds remain separate. */
static void underwater_collision(Tr5Motion *w, Tr5Player *p, const Tr5Player *old) {
    p->move_angle = (int16_t)(p->yaw + (p->pitch < -16384 || p->pitch > 16384 ? 32768 : 0));
    int height = abs(mul_shift(tr5_sin(w, p->pitch), 762, 14));
    int minimum = p->suit.active ? 264 : 200;
    if (height < minimum)
        height = minimum;
    Tr5Player probe = *p;
    probe.y += height / 2;
    Tr5Contact c = tr5_contact_radius(w, &probe, old, height, 32512, -64, 400, 0, 300);
    probe.move_angle = (int16_t)(p->move_angle + 8192);
    Tr5Contact left = tr5_contact_radius(w, &probe, old, height, 32512, -64, 400, 0, 300);
    probe.move_angle = (int16_t)(p->move_angle - 8192);
    Tr5Contact right = tr5_contact_radius(w, &probe, old, height, 32512, -64, 400, 0, 300);
    tr5_shift_player(p, &c);
    int before_pitch = p->pitch, before_yaw = p->yaw;
    int hard_contact = (c.type == 1 && abs(p->pitch) > 4550) || c.type == 2 ||
                       c.type == 4 || (c.type == 8 && p->pitch >= -8190);
    if (c.type == 1) {
        if (p->pitch > 4550)
            p->pitch += 182;
        else if (p->pitch < -4550)
            p->pitch -= 182;
        else if (p->pitch > 910)
            p->pitch += 91;
        else if (p->pitch < -910)
            p->pitch -= 91;
        else if (p->pitch > 0)
            p->pitch += 45;
        else if (p->pitch < 0)
            p->pitch -= 45;
        else
            p->fall = 0;
        int side = left.type == 2 || left.type == 4 ? left.type : right.type;
        if (side == 2)
            p->yaw += 364;
        else if (side == 4)
            p->yaw -= 364;
    } else if (c.type == 8) {
        if (p->pitch >= -8190)
            p->pitch -= 182;
    } else if (c.type == 16)
        p->fall = 0;
    else if (c.type == 2)
        p->yaw += 364;
    else if (c.type == 4)
        p->yaw -= 364;
    else if (c.type == 32) {
        p->x = old->x;
        p->y = old->y;
        p->z = old->z;
        p->fall = 0;
    }
    if (c.mid.floor < 0 && c.mid.floor != TR5_NO_HEIGHT) {
        p->y += c.mid.floor;
        p->pitch += 182;
    }
    /* 4592c2. A fast deflection increases breathing load once per cooldown. */
    if (p->suit.active && !p->suit.impact_delay && p->fall > 100 &&
        (hard_contact || (c.mid.floor < 0 && c.mid.floor != TR5_NO_HEIGHT)) &&
        (p->pitch != before_pitch || p->yaw != before_yaw)) {
        (void)tr5_random_control(w);
        if (p->nsounds < 16)
            p->sounds[p->nsounds++] = 244;
        p->suit.impact_delay = 30;
        if (p->suit.stress < 96)
            p->suit.stress += 16;
    }
    if (c.type == 32)
        return;
    Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
    int depth = tr5_water_depth(w, q.room, p->x, p->y, p->z);
    if (depth == TR5_NO_HEIGHT) {
        p->x = old->x;
        p->y = old->y;
        p->z = old->z;
        p->fall = 0;
    } else if (depth <= 512) {
        tr5_set_animation(w, p, 192);
        p->state = 55;
        p->goal = 2;
        p->water_status = 4;
        p->pitch = p->roll = p->speed = p->fall = 0;
        p->gravity = 0;
        p->y = q.floor;
    }
}
static void underwater_tick(Tr5Motion *w, Tr5Player *p, unsigned input) {
    input = tr5_look_input(p, input);
    Tr5Player old = *p;
    p->blocked = 0;
    tr5_water_control(w, p, input);
    int decay = p->suit.active ? 91 : 364;
    p->turn -= clamp(p->turn, -decay, decay);
    p->yaw = (int16_t)(p->yaw + p->turn);
    if (p->suit.active)
        suit_motion(p);
    p->roll = (int16_t)(p->roll < -364 ? p->roll + 364 : p->roll > 364 ? p->roll - 364 : 0);
    p->pitch = (int16_t)clamp(p->pitch, -15470, 15470);
    int bank = p->suit.active ? 8008 : 4004;
    p->roll = (int16_t)clamp(p->roll, -bank, bank);
    tr5_animate(w, p);
    p->y -= mul_shift(tr5_sin(w, p->pitch), p->fall, 16);
    p->x += mul_shift(mul_shift(tr5_sin(w, p->yaw), p->fall, 16), tr5_cos(w, p->pitch), 14);
    p->z += mul_shift(mul_shift(tr5_cos(w, p->yaw), p->fall, 16), tr5_cos(w, p->pitch), 14);

    if (p->state == 44) {
        p->health = p->air = -1;
        p->gun_status = 1;
        int surface = tr5_water_height(w, p->room, p->x, p->z);
        if (surface != TR5_NO_HEIGHT && surface < p->y - 100)
            p->y -= 5;
    }
    if (p->state == 39)
        p->move_angle = p->yaw; /* 44d110 queries contact without applying a displacement. */
    else
        underwater_collision(w, p, &old);
    Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
    if (q.valid)
        p->room = (int16_t)q.room;
    p->ticks++;
}
void tr5_underwater_tick(Tr5Motion *w, Tr5Player *p, unsigned input) { underwater_tick(w, p, input); }
/* Root surface collision/exit 457e50, 458100, 458240. */
static void water_clear_pose(Tr5Player *p) {
    p->head_yaw = p->head_pitch = p->torso_yaw = p->torso_pitch = 0;
}
void tr5_water_transition(const Tr5Motion *w, Tr5Player *p) {
    int previous = p->water_status, surface = tr5_water_height(w, p->room, p->x, p->z),
        depth = tr5_water_depth(w, p->room, p->x, p->y, p->z);
    int d = surface == TR5_NO_HEIGHT ? TR5_NO_HEIGHT : p->y - surface;
    p->water_surface_distance = -d;
    int wet = p->room >= 0 && (uint32_t)p->room < w->nr && (w->rooms[p->room].flags & 1);
    if (previous == 0) {
        if (d == TR5_NO_HEIGHT || d < 256)
            return;
        if (depth > 474 && wet) {
            p->water_status = 1;
            p->air = 1800;
            p->gravity = 0;
            p->y += 100;
            Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
            if (q.valid)
                p->room = (int16_t)q.room;
            if (p->state == 52 || p->state == 53) {
                p->pitch = (int16_t)(p->state == 52 ? -8190 : -15470);
                p->goal = 35;
                tr5_animate(w, p);
                p->fall = (int16_t)(p->fall * 2);
            } else {
                int fall = p->fall;
                tr5_set_animation(w, p, 112);
                p->state = 35;
                p->goal = 17;
                p->pitch = -8190;
                p->fall = (int16_t)(fall * 3 / 2);
            }
            water_clear_pose(p);
        } else if (depth <= 474 && d > 256) {
            p->water_status = 4;
            if (!p->gravity)
                p->goal = 2;
        }
    }
    if (previous == 4 || previous == 0) {
        if (d < 256) {
            p->water_status = 0;
            if (p->state == 65)
                p->goal = 1;
        } else if (d > 730) {
            int state = p->state;
            tr5_set_animation(w, p, state == 16 ? 140 : state == 21 ? 144 : state == 22 ? 143 : 116);
            p->state = p->goal = (int16_t)(state == 16 ? 47 : state == 21 ? 49 : state == 22 ? 48 : 34);
            p->water_status = 2;
            p->y += 1 - d;
            p->pitch = p->roll = p->fall = 0;
            p->gravity = 0;
            p->dive_count = 0;
            water_clear_pose(p);
            Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
            if (q.valid)
                p->room = (int16_t)q.room;
        }
    } else if (previous == 1) {
        Tr5Query upper = tr5_query(w, p->room, p->x, p->y - 256, p->z);
        int upper_wet = upper.room >= 0 && (uint32_t)upper.room < w->nr && (w->rooms[upper.room].flags & 1);
        if (depth != TR5_NO_HEIGHT && abs(d) < 256 && !upper_wet && p->animation != 114 &&
            p->animation != 119) {
            p->water_status = 2;
            p->y = surface + 1;
            tr5_set_animation(w, p, 114);
            p->state = p->goal = 33;
            p->fall = p->pitch = p->roll = 0;
            p->dive_count = 11;
            water_clear_pose(p);
            Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
            if (q.valid)
                p->room = (int16_t)q.room;
        } else if (!wet) {
            if (depth != TR5_NO_HEIGHT && abs(d) < 256) {
                p->water_status = 2;
                p->y = surface;
                tr5_set_animation(w, p, 114);
                p->state = p->goal = 33;
                p->fall = p->pitch = p->roll = 0;
                p->dive_count = 11;
                water_clear_pose(p);
                Tr5Query q = tr5_query(w, p->room, p->x, p->y - 381, p->z);
                if (q.valid)
                    p->room = (int16_t)q.room;
            } else {
                int speed = p->fall / 4;
                tr5_set_animation(w, p, 34);
                p->state = p->goal = 3;
                p->water_status = 0;
                p->speed = (int16_t)speed;
                p->fall = 0;
                p->gravity = 1;
                p->pitch = p->roll = 0;
                water_clear_pose(p);
            }
        }
    } else if (previous == 2 && !wet) {
        if (d > 256) {
            tr5_set_animation(w, p, 103);
            p->state = 2;
            p->goal = 65;
            p->water_status = 4;
            p->fall = p->pitch = p->roll = 0;
            water_clear_pose(p);
        } else {
            int speed = p->fall / 4;
            tr5_set_animation(w, p, 34);
            p->state = p->goal = 3;
            p->water_status = 0;
            p->speed = (int16_t)speed;
            p->fall = 0;
            p->gravity = 1;
            p->pitch = p->roll = 0;
            water_clear_pose(p);
        }
    }
}
static void surface_dive(const Tr5Motion *w, Tr5Player *p) {
    tr5_set_animation(w, p, 119);
    p->state = 35;
    p->goal = 17;
    p->pitch = -8190;
    p->fall = 80;
    p->water_status = 1;
}
static void surface_exit(const Tr5Motion *w, Tr5Player *p, const Tr5Contact *c, unsigned input) {
    int angle, h = c->front.floor + 700;
    if (c->type != 1 || !(input & TR5_ACTION) || p->gun_status || abs(c->left.floor - c->right.floor) >= 60 ||
        c->front.ceiling > 0 || c->mid.ceiling > -384 || h <= -512 || h > 316 ||
        !tr5_cardinal_yaw(p->yaw, 6370, &angle))
        return;
    p->y += h - 5;
    p->yaw = (int16_t)angle;
    Tr5Query q = tr5_query(w, p->room, p->x, p->y - 381, p->z);
    if (q.valid)
        p->room = (int16_t)q.room;
    int quad = (uint16_t)p->yaw >> 14;
    if (quad == 0)
        p->z = (p->z & ~1023) + 1124;
    else if (quad == 1)
        p->x = (p->x & ~1023) + 1124;
    else if (quad == 2)
        p->z = (p->z & ~1023) - 100;
    else
        p->x = (p->x & ~1023) - 100;
    tr5_set_animation(w, p, h < -128 ? 111 : h < 128 ? 191 : 193);
    p->state = 55;
    p->goal = 2;
    p->water_status = 0;
    p->gun_status = 1;
    p->gravity = 0;
    p->pitch = p->roll = p->speed = p->fall = 0;
}
void tr5_surface_tick(const Tr5Motion *w, Tr5Player *p, unsigned input) {
    input = tr5_look_input(p, input);
    Tr5Player old = *p;
    p->blocked = 0;
    p->nsounds = 0;
    tr5_water_control(w, p, input);
    p->roll = (int16_t)(p->roll < -364 ? p->roll + 364 : p->roll > 364 ? p->roll - 364 : 0);
    tr5_animate(w, p);
    p->x += mul_shift(tr5_sin(w, p->move_angle), p->fall, 16);
    p->z += mul_shift(tr5_cos(w, p->move_angle), p->fall, 16);
    int state = p->state;
    p->move_angle = (int16_t)(p->yaw + (state == 47   ? 32768
                                        : state == 48 ? -16384
                                        : state == 49 ? 16384
                                                      : 0));
    if (state == 33 && p->goal == 17)
        surface_dive(w, p);
    Tr5Player probe = *p;
    probe.y += 700;
    Tr5Contact c = tr5_contact(w, &probe, &old, 800, 32512, state == 34 ? -384 : -128, 100, 0);
    tr5_shift_player(p, &c);
    if ((c.type & 0x39) || (c.mid.floor < 0 && (c.mid.type == 2 || c.mid.type == 3))) {
        p->fall = 0;
        p->x = old.x;
        p->y = old.y;
        p->z = old.z;
    } else if (c.type == 2)
        p->yaw += 910;
    else if (c.type == 4)
        p->yaw -= 910;
    int surface = tr5_water_height(w, p->room, p->x, p->z);
    if (surface - p->y <= -100)
        surface_dive(w, p);
    else if (c.type != 1 && c.mid.type != 2 && c.mid.type != 3 && c.mid.floor < 0) {
        if (c.mid.floor < -128) {
            tr5_set_animation(w, p, 190);
            p->state = 55;
            p->goal = 2;
        } else if (p->goal == 48)
            p->goal = 22;
        else if (p->goal == 49)
            p->goal = 21;
        else {
            tr5_set_animation(w, p, 177);
            p->state = p->goal = 65;
        }
        p->y += c.front.floor + 695;
        p->water_status = 4;
        p->gravity = 0;
        p->pitch = p->roll = p->speed = p->fall = 0;
        Tr5Query q = tr5_query(w, p->room, p->x, p->y - 381, p->z);
        if (q.valid)
            p->room = (int16_t)q.room;
    }
    if (state == 34)
        surface_exit(w, p, &c, input);
    Tr5Query q = tr5_query(w, p->room, p->x, p->y + 100, p->z);
    if (q.valid)
        p->room = (int16_t)q.room;
    p->ticks++;
}
