#include "tr5_player_internal.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

/* Static-world portion of GetCollisionInfo (TR4-derived candidate, TR5 wrapper 0x444f80) and dry-land
   responses. Included by runtime.c to share the original fixed-point arithmetic helpers. */
static Tr5Sample sample(const Tr5Motion *w, const Tr5Player *p, int x, int z, int height) {
    Tr5Query q = tr5_query(w, p->room, x, p->y - height - 160, z);
    Tr5Sample s = {q.floor == TR5_NO_HEIGHT ? TR5_NO_HEIGHT : q.floor - p->y,
                   q.ceiling == TR5_NO_HEIGHT ? TR5_NO_HEIGHT : q.ceiling - (p->y - height), q.type};
    return s;
}
static int grid_shift(int a, int b) {
    return (a >> 10) == (b >> 10) ? 0 : (b >> 10) > (a >> 10) ? 1025 - (a & 1023) : -1 - (a & 1023);
}
static int invalid_sample(Tr5Sample s, int down, int up, int ceiling) {
    return s.floor > down || s.floor < up || s.ceiling > ceiling;
}
Tr5Contact tr5_contact_radius(const Tr5Motion *w, const Tr5Player *p, const Tr5Player *old, int height,
                              int down, int up, int ceiling, int flags, int r) {
    Tr5Contact c = {0};
    int quad = ((uint16_t)(p->move_angle + 8192)) >> 14;
    int fx = mul_shift(tr5_sin(w, p->move_angle), r, 14), fz = mul_shift(tr5_cos(w, p->move_angle), r, 14);
    const int corners[4][4] = {{-r, r, r, r}, {r, r, r, -r}, {r, -r, -r, -r}, {-r, -r, -r, r}};
    if (quad == 0)
        fz = r;
    else if (quad == 1)
        fx = r;
    else if (quad == 2)
        fz = -r;
    else
        fx = -r;
    int lx = p->x + corners[quad][0], lz = p->z + corners[quad][1], rx = p->x + corners[quad][2],
        rz = p->z + corners[quad][3];
    /* 0x411380 continues from the room resolved by the centre query. Starting
       again in the item's room can miss a side portal while crossing a stack. */
    Tr5Player front_player = *p;
    Tr5Query centre = tr5_query(w, p->room, p->x, p->y - height - 160, p->z);
    front_player.room = (int16_t)centre.room;
    c.mid = sample(w, p, p->x, p->z, height);
    c.front = sample(w, &front_player, p->x + fx, p->z + fz, height);
    c.left = sample(w, p, lx, lz, height);
    c.right = sample(w, p, rx, rz, height);
    Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
    if (q.floor <= p->y + 512) {
        c.tilt_x = q.tilt_x;
        c.tilt_z = q.tilt_z;
    }
    if (c.front.type == 2 || c.front.type == 3) {
        Tr5Sample further = sample(w, &front_player, p->x + fx * 2, p->z + fz * 2, height);
        if ((flags & 3) && c.front.floor < c.mid.floor && further.floor < c.front.floor && c.front.floor < 0)
            c.front.floor = -32767;
        else if ((flags & 4) && c.front.floor > c.mid.floor)
            c.front.floor = 512;
    }
    Tr5Sample *sides[] = {&c.left, &c.right};
    for (int i = 0; i < 2; i++)
        if (sides[i]->type == 2 || sides[i]->type == 3) {
            if ((flags & 3) == 1 && sides[i]->floor < 0)
                sides[i]->floor = -32767;
            else if ((flags & 4) && sides[i]->floor > 0)
                sides[i]->floor = 512;
        }
    if (c.mid.floor == TR5_NO_HEIGHT || c.mid.floor - c.mid.ceiling <= 0) {
        c.sx = old->x - p->x;
        c.sy = old->y - p->y;
        c.sz = old->z - p->z;
        c.type = c.mid.floor == TR5_NO_HEIGHT ? 1 : 32;
        return c;
    }
    if (c.mid.ceiling >= 0) {
        c.sy = c.mid.ceiling;
        c.type = 8;
    }
    if (invalid_sample(c.front, down, up, ceiling)) {
        c.type = 1;
        if (c.front.type == 3 || c.front.type == 4) {
            c.sx = old->x - p->x;
            c.sz = old->z - p->z;
        } else if (quad == 0 || quad == 2) {
            c.sx = old->x - p->x;
            c.sz = grid_shift(p->z + fz, p->z);
        } else {
            c.sx = grid_shift(p->x + fx, p->x);
            c.sz = old->z - p->z;
        }
        return c;
    }
    if (c.front.ceiling == ceiling) {
        c.sx = old->x - p->x;
        c.sy = old->y - p->y;
        c.sz = old->z - p->z;
        c.type = 16;
        return c;
    }
    for (int i = 0; i < 2; i++)
        if (invalid_sample(*sides[i], down, up, ceiling)) {
            c.type = i ? 4 : 2;
            if (sides[i]->type == 4) {
                c.sx = old->x - p->x;
                c.sz = old->z - p->z;
            } else if (quad == 0 || quad == 2)
                c.sx = grid_shift(i ? rx : lx, p->x + fx);
            else
                c.sz = grid_shift(i ? rz : lz, p->z + fz);
            return c;
        }
    return c;
}
Tr5Contact tr5_contact(const Tr5Motion *w, const Tr5Player *p, const Tr5Player *old, int height, int down,
                       int up, int ceiling, int flags) {
    return tr5_contact_radius(w, p, old, height, down, up, ceiling, flags, 100);
}
void tr5_shift_player(Tr5Player *p, Tr5Contact *c) {
    p->x += c->sx;
    p->y += c->sy;
    p->z += c->sz;
    c->sx = c->sy = c->sz = 0;
}
void tr5_animation_only(const Tr5Motion *w, Tr5Player *p, int a) {
    p->animation = (int16_t)a;
    p->frame = w->animations[a].base;
}
static int ceiling_stop(const Tr5Motion *w, Tr5Player *p, const Tr5Player *old, Tr5Contact *c) {
    if (c->type != 8 && c->type != 32)
        return 0;
    p->x = old->x;
    p->y = old->y;
    p->z = old->z;
    tr5_set_animation(w, p, 11);
    p->speed = p->fall = 0;
    p->gravity = 0;
    p->blocked = 1;
    return 1;
}
static int edge_deflect(Tr5Player *p, Tr5Contact *c) {
    if (c->type == 1 || c->type == 16) {
        tr5_shift_player(p, c);
        p->gravity = 0;
        p->goal = 2;
        p->speed = 0;
        p->blocked = 1;
        return 1;
    }
    if (c->type == 2 || c->type == 4) {
        tr5_shift_player(p, c);
        p->yaw = (int16_t)(p->yaw + (c->type == 2 ? 910 : -910));
    }
    return 0;
}
static void collide_stop(const Tr5Motion *w, Tr5Player *p, const Tr5Player *old, unsigned input) {
    if (old->state == 2 || old->state == 6 || old->state == 7 || old->state == 20) {
        p->state = old->state;
        p->animation = old->animation;
        p->frame = old->frame;
        p->goal = (input & TR5_LEFT) ? 7 : (input & TR5_RIGHT) ? 6 : 2;
        tr5_animate(w, p);
    } else
        tr5_animation_only(w, p, 11);
}
static int fallen(const Tr5Motion *w, Tr5Player *p, Tr5Contact *c, int threshold) {
    if (c->mid.floor <= threshold)
        return 0;
    tr5_set_animation(w, p, 34);
    p->gravity = 1;
    p->fall = 0;
    return 1;
}
static int slide(const Tr5Motion *w, Tr5Player *p, Tr5Contact *c) {
    int x = c->tilt_x, z = c->tilt_z;
    if (abs(x) <= 2 && abs(z) <= 2)
        return 0;
    int direction = x > 2 ? -16384 : x < -2 ? 16384 : 0;
    if (z > 2 && z > abs(x))
        direction = -32768;
    else if (z < -2 && -z > abs(x))
        direction = 0;
    tr5_shift_player(p, c);
    int diff = (int16_t)(direction - p->yaw), forward = diff >= -16384 && diff <= 16384;
    if (p->state != (forward ? 24 : 32) || p->slide_angle != direction) {
        tr5_set_animation(w, p, forward ? 70 : 104);
        p->yaw = (int16_t)(direction - (forward ? 0 : 32768));
    }
    p->move_angle = p->slide_angle = (int16_t)direction;
    return 1;
}
static int landing_damage(Tr5Player *p) {
    int d = p->fall - 140;
    if (d > 14)
        p->health = -1;
    else if (d > 0)
        p->health = (int16_t)(p->health - 1000 * d * d / 196);
    return p->health <= 0;
}
static void jump_deflect(const Tr5Motion *w, Tr5Player *p, Tr5Contact *c) {
    tr5_shift_player(p, c);
    if (c->type == 1 || c->type == 16) {
        /* Root 0x445b30/0x445b60 explicitly sets states; animation 31's stored
           state is not the collision state (14). */
        if (c->mid.floor > 512) {
            tr5_animation_only(w, p, 32);
            p->frame++;
            p->state = p->goal = 9;
        } else if (c->mid.floor <= 128) {
            tr5_animation_only(w, p, 31);
            p->state = p->goal = 14;
        }
        p->speed = (int16_t)(p->speed / 4);
        p->move_angle = (int16_t)(p->move_angle + 32768);
        if (p->fall <= 0)
            p->fall = 1;
    } else if (c->type == 2 || c->type == 4)
        p->yaw = (int16_t)(p->yaw + (c->type == 2 ? 910 : -910));
    else if (c->type == 8) {
        if (p->fall <= 0)
            p->fall = 1;
    } else if (c->type == 32) {
        p->x -= mul_shift(tr5_sin(w, p->move_angle), 400, 14);
        p->z -= mul_shift(tr5_cos(w, p->move_angle), 400, 14);
        p->speed = 0;
        c->mid.floor = 0;
        if (p->fall <= 0)
            p->fall = 16;
    }
}
static int extra_ground_collision(const Tr5Motion *w, Tr5Player *p, const Tr5Player *old, unsigned input) {
    int state = p->state;
    if (state == 5 || state == 16 || state == 21 || state == 22 || state == 23 || state == 45) {
        int side = state == 21 || state == 22, roll = state == 23 || state == 45;
        p->move_angle = (int16_t)(p->yaw + (side ? (state == 21 ? 16384 : -16384) : state == 45 ? 0 : 32768));
        p->gravity = 0;
        p->fall = 0;
        Tr5Contact c = tr5_contact(w, p, old, 762,
                                   side          ? 128
                                   : state == 16 ? 384
                                                 : 32512,
                                   side ? -128 : -384, 0,
                                   roll         ? 1
                                   : state == 5 ? 4
                                                : 5);
        if (ceiling_stop(w, p, old, &c))
            return 1;
        if (roll) {
            if (slide(w, p, &c))
                return 1;
            if (c.mid.floor > (state == 23 ? 200 : 384)) {
                tr5_set_animation(w, p, state == 23 ? 93 : 34);
                p->gravity = 1;
                return 1;
            }
            tr5_shift_player(p, &c);
        } else {
            if (state == 5 && c.mid.floor > 200) {
                tr5_set_animation(w, p, 93);
                p->gravity = 1;
                return 1;
            }
            if (state == 5 && slide(w, p, &c))
                return 1;
            if (edge_deflect(p, &c))
                collide_stop(w, p, old, input);
            if (state != 5 && fallen(w, p, &c, 384))
                return 1;
            if (state == 16 && c.mid.floor > 128 && c.mid.floor < 384)
                tr5_animation_only(w, p, p->frame >= 964 && p->frame <= 993 ? 62 : 61);
            if (state != 5 && slide(w, p, &c))
                return 1;
        }
        if (c.mid.floor != TR5_NO_HEIGHT)
            p->y += c.mid.floor;
        return 1;
    }
    if (state == 71 || state == 72 || state == 80 || state == 81 || state == 84 || state == 85 ||
        state == 86 || state == 105 || state == 106) {
        int crouch = state == 71 || state == 72 || state == 105 || state == 106,
            turn = state == 84 || state == 85;
        p->gravity = 0;
        p->fall = 0;
        if (!turn)
            p->move_angle = (int16_t)(p->yaw + (state == 86 ? 32768 : 0));
        Tr5Contact c = tr5_contact_radius(w, p, old, 400, crouch ? 384 : 255, crouch ? -384 : -255,
                                          crouch ? 0 : 400, crouch ? 1 : 5,
                                          crouch        ? 100
                                          : state == 86 ? 250
                                                        : 200);
        if (state == 81 || state == 86) {
            if (c.type == 1 || c.type == 16) {
                tr5_shift_player(p, &c);
                p->speed = 0;
                p->state = p->goal = 80;
                if (p->animation != 263)
                    tr5_animation_only(w, p, 263);
                return 1;
            }
            if (c.type == 2 || c.type == 4) {
                tr5_shift_player(p, &c);
                p->yaw = (int16_t)(p->yaw + (c.type == 2 ? 364 : -364));
            }
        }
        if (!turn && fallen(w, p, &c, 384)) {
            p->gun_status = 0;
            return 1;
        }
        if (slide(w, p, &c))
            return 1;
        if (!turn) {
            if (crouch || state == 80)
                p->low_clearance = c.mid.ceiling >= -362;
            tr5_shift_player(p, &c);
        }
        if (c.mid.floor != TR5_NO_HEIGHT && (crouch || c.mid.floor > -256))
            p->y += c.mid.floor;
        if (state == 71 || state == 72) {
            if (!(input & TR5_CROUCH) && !p->low_clearance && p->animation == 222)
                p->goal = 2;
            else if (input & TR5_LEFT)
                p->goal = 105;
            else if (input & TR5_RIGHT)
                p->goal = 106;
        }
        if (state == 80) {
            if (!(input & TR5_CROUCH) && !p->low_clearance)
                p->goal = 71;
            else if (p->animation == 263 || p->animation == 264) {
                if (input & TR5_FORWARD) {
                    Tr5Query q = tr5_ahead_query(w, p, p->yaw, 256, 762);
                    if (q.floor - p->y > -255 && q.floor - p->y < 255 && q.type != 2)
                        p->goal = 81;
                } else if (input & TR5_BACK) {
                    Tr5Query q = tr5_ahead_query(w, p, p->yaw, -300, 762);
                    if (q.floor - p->y > -255 && q.floor - p->y < 255 && q.type != 2 &&
                        q.ceiling <= p->y + 128)
                        p->goal = 86;
                    else if ((input & TR5_ACTION) && q.floor - p->y > 768 && q.ceiling <= p->y + 128) {
                        /* 443b62..443d98: sample both shoulders before backing off. */
                        Tr5Player side = *p;
                        int clear = 1;
                        for (int d = -128; d <= 128; d += 256) {
                            side.x = p->x + ((d * tr5_cos(w, p->yaw)) >> 14);
                            side.z = p->z - ((d * tr5_sin(w, p->yaw)) >> 14);
                            if (tr5_ahead_query(w, &side, p->yaw, -300, 762).floor - p->y <= 768)
                                clear = 0;
                        }
                        if (clear) {
                            p->yaw = (int16_t)((p->yaw + 8192) & 0xc000);
                            switch ((uint16_t)p->yaw >> 14) {
                            case 0:
                                p->z = (p->z & ~1023) + 225;
                                break;
                            case 1:
                                p->x = (p->x & ~1023) + 225;
                                break;
                            case 2:
                                p->z = (p->z | 1023) - 225;
                                break;
                            default:
                                p->x = (p->x | 1023) - 225;
                                break;
                            }
                            p->goal = 88;
                        }
                    }
                } else if (input & TR5_LEFT)
                    tr5_set_animation(w, p, 269);
                else if (input & TR5_RIGHT)
                    tr5_set_animation(w, p, 270);
            }
        }
        if (state == 86)
            p->move_angle = p->yaw;
        return 1;
    }
    return 0;
}

/* Flat ledge traversal began as a TR4 candidate. TR5 comparisons now cover
   512/768 vaults, a 1024 grab/climb and the original-start tutorial route.
   Root jump-up collision 448640, reach 448cd0, hang 4498d0 and hang adjust
   4460f0 are behavioral authorities; other branches remain unverified. */
int tr5_frame_bound(const Tr5Motion *w, const Tr5Player *p, int component) {
    int bounds[6];
    return tr5_frame_bounds(w, p, bounds) ? bounds[component] : 0;
}
int tr5_cardinal_yaw(int angle, int tolerance, int *aligned) {
    int nearest = ((uint16_t)(angle + 8192) >> 14) * 16384;
    if (abs((int16_t)(angle - nearest)) > tolerance)
        return 0;
    *aligned = (int16_t)nearest;
    return 1;
}
static void align_wall(Tr5Player *p, int distance) {
    int quad = (uint16_t)p->yaw >> 14;
    if (quad == 0)
        p->z = (p->z | 1023) - distance;
    else if (quad == 1)
        p->x = (p->x | 1023) - distance;
    else if (quad == 2)
        p->z = (p->z & ~1023) + distance;
    else
        p->x = (p->x & ~1023) + distance;
}
/* Climb flags are directional, in +Z,+X,-Z,-X order. */
int tr5_ladder_face(const Tr5Motion *w, const Tr5Player *p) {
    int sector;
    Tr5Sector *s = tr5_sector_at(w, p->room, p->x, p->z, 0, &sector);
    unsigned at = tr5_floor_data(w, s, p->x, p->z);
    while (at && at < w->nfloor) {
        unsigned h = tr5_word(w, at++), t = h & 31;
        if (t == 6)
            return (h & (0x100u << ((uint16_t)(p->yaw + 8192) >> 14))) != 0;
        if (h & 0x8000 || (!tr5_floor_shape(t) && !tr5_ceiling_shape(t)))
            break;
        at++;
    }
    return 0;
}

/* 4510e0, 450e20, 451f00 and 452110. On continuous walls the
   animation moves Lara by two clicks per cycle, with checks at each half. */
static void ladder_collision(const Tr5Motion *w, Tr5Player *p, const Tr5Player *old, unsigned input) {
    p->gravity = p->fall = 0;
    if (!(input & TR5_ACTION) || p->health <= 0) {
        tr5_set_animation(w, p, 34);
        p->state = p->goal = 3;
        p->head_pitch = p->head_yaw = p->torso_pitch = p->torso_yaw = 0;
        p->gravity = p->fall = 1;
        p->speed = 2;
        p->gun_status = 0;
        return;
    }
    if (p->state == 58 || p->state == 60) {
        int side = p->state == 58 ? -1 : 1;
        Tr5Player test = *p;
        test.x += mul_shift(tr5_sin(w, p->yaw + side * 16384), 220, 14);
        test.z += mul_shift(tr5_cos(w, p->yaw + side * 16384), 220, 14);
        Tr5Query q = tr5_query(w, p->room, test.x, p->y - 381, test.z);
        Tr5Query front = tr5_ahead_query(w, &test, p->yaw, 104, 762);
        if (!q.valid || q.ceiling > p->y - 762 || !tr5_ladder_face(w, old) ||
            (front.valid && front.floor > p->y - 512 + 70)) {
            p->x = old->x;
            p->z = old->z;
            tr5_set_animation(w, p, 164);
        }
        return;
    }
    if (p->animation == 164 && p->goal != 19 && p->goal != 138) {
        Tr5Query q = tr5_query(w, p->room, p->x, p->y, p->z);
        if ((input & TR5_FORWARD) && q.valid && p->y - q.ceiling >= 1024)
            p->goal = 57;
        else if ((input & TR5_BACK) && q.valid && q.floor - p->y >= 512)
            p->goal = 61;
        return;
    }
    if (p->animation != 161 && p->animation != 168)
        return;
    int up = p->animation == 161;
    int f = p->frame - w->animations[p->animation].base;
    if (f != 0 && f != 28 && f != 29 && f != 57)
        return;
    int shift = (up ? -1 : 1) * (f == 0 ? 0 : f == 57 ? 512 : 256);
    /* 451200 / 451ff3. Test both hands at the next half-cycle.
       451398 returns -2 for a low exit with 512..762 units of headroom. */
    if (up && (input & TR5_FORWARD)) {
        int top = p->y + shift - 1024;
        int sx = tr5_sin(w, p->yaw) >> 14, sz = tr5_cos(w, p->yaw) >> 14;
        int ledge[2], clear = 1, low = 0;
        for (int n = 0; n < 2; n++) {
            int side = n ? 220 : -220;
            Tr5Query ahead =
                tr5_query(w, p->room, p->x + 104 * sx + side * sz, top, p->z + 104 * sz - side * sx);
            ledge[n] = ahead.floor - top;
            if (!ahead.valid || ledge[n] <= 128 || ahead.ceiling - top >= 512 ||
                ahead.floor - ahead.ceiling < 512)
                clear = 0;
            if (ahead.floor - ahead.ceiling <= 762)
                low = 1;
        }
        if (clear && abs(ledge[0] - ledge[1]) <= 120) {
            p->y += shift;
            p->goal = 56;
            tr5_animate(w, p);
            /* 452045: animation 473 supplies the crouching exit offset. */
            p->goal = low ? 138 : 19;
            if (!low)
                p->y += (ledge[0] + ledge[1]) / 2 - 256;
            return;
        }
    }
    Tr5Query q = tr5_query(w, p->room, p->x, p->y + shift, p->z);
    if (!(input & (up ? TR5_FORWARD : TR5_BACK)) || !q.valid ||
        (up ? p->y + shift - q.ceiling < 1024 : q.floor - p->y - shift < 512)) {
        p->y += shift;
        p->goal = 56;
        tr5_animate(w, p);
    } else
        p->goal = p->state;
}
static int try_vault(const Tr5Motion *w, Tr5Player *p, Tr5Contact *c, unsigned input) {
    int angle;
    if (!(input & TR5_ACTION) || p->gun_status || c->type != 1 || !tr5_cardinal_yaw(p->yaw, 5460, &angle))
        return 0;
    int front = c->front.floor;
    if (abs(c->left.floor - c->right.floor) >= 60)
        return 0;
    if (front >= -896 && front <= -384) {
        if (front - c->front.ceiling < 0 || c->left.floor - c->left.ceiling < 0 ||
            c->right.floor - c->right.ceiling < 0)
            return 0;
        int high = front < -640;
        tr5_animation_only(w, p, high ? 42 : 50);
        p->state = 19;
        p->goal = 2;
        p->y += front + (high ? 768 : 512);
        p->gun_status = 1;
    } else if (front < -1920 && tr5_ladder_face(w, p) && c->mid.ceiling < -1152) {
        tr5_set_animation(w, p, 11);
        p->goal = 28;
        p->fall_override = -116;
        tr5_animate(w, p);
    } else if (front >= -1920 && front < -896) {
        tr5_set_animation(w, p, 11);
        p->goal = 28;
        p->fall_override = (int16_t)(-3 - (int)sqrt((double)(-9600 - 12 * front)));
        tr5_animate(w, p);
    } else
        return 0;
    p->yaw = (int16_t)angle;
    tr5_shift_player(p, c);
    align_wall(p, 100);
    return 1;
}
int tr5_vault_control(const Tr5Motion *w, Tr5Player *p, unsigned input) {
    p->move_angle = p->yaw;
    Tr5Contact c = tr5_contact_radius(w, p, p, 762, 32512, -384, 0, 1, 102);
    return try_vault(w, p, &c, input);
}
static int grab_ledge(const Tr5Motion *w, Tr5Player *p, Tr5Contact *c, unsigned input, int standing) {
    int angle;
    if (!(input & TR5_ACTION) || p->gun_status || c->type != 1 || c->mid.ceiling > -384 ||
        (!standing && c->mid.floor < 200) || !tr5_cardinal_yaw(p->yaw, 6370, &angle))
        return 0;
    /* 444890 and 44886a use a 256-unit boundary when grabbing a ladder. */
    int top = p->y + tr5_frame_bound(w, p, 2);
    if (standing && p->fall >= 0 && tr5_ladder_face(w, p) && (top >> 8) != ((top + p->fall) >> 8)) {
        int edge = (p->fall > 0 ? top + p->fall : top) & ~255;
        tr5_set_animation(w, p, 96);
        p->frame += 12;
        p->y = edge - tr5_frame_bound(w, p, 2) + 4;
        p->yaw = (int16_t)angle;
        /* 4449b0 shifts the wall axis before 448876 applies both offsets. */
        p->x += c->sx * ((angle & 16384) ? 2 : 1);
        p->z += c->sz * ((angle & 16384) ? 1 : 2);
        p->gravity = p->speed = p->fall = 0;
        p->gun_status = 1;
        return 1;
    }
    int d = c->front.floor - tr5_frame_bound(w, p, 2);
    if (!((d <= 0 && d + p->fall >= 0) || (d >= 0 && d + p->fall <= 0)) ||
        abs(c->left.floor - c->right.floor) >= 60)
        return 0;
    tr5_set_animation(w, p, 96);
    if (standing)
        p->frame += 12;
    p->y += c->front.floor - tr5_frame_bound(w, p, 2);
    p->yaw = (int16_t)angle;
    p->x += c->sx;
    p->z += c->sz;
    if (!standing)
        align_wall(p, 100);
    p->gravity = !standing;
    p->speed = (int16_t)(standing ? 0 : 2);
    p->fall = (int16_t)(standing ? 0 : 1);
    p->gun_status = 1;
    return 1;
}
static int hang_adjust(const Tr5Motion *w, Tr5Player *p, const Tr5Player *old, unsigned input,
                       Tr5Contact *out) {
    int quad = (uint16_t)(p->yaw + 8192) >> 14;
    int facing = p->move_angle;
    Tr5Query ahead = tr5_ahead_query(w, p, facing, 100, 762);
    int near_floor = ahead.floor - p->y < 200;
    Tr5Query roof = tr5_ahead_query(w, p, facing, 100, 0);
    int ahead_ceiling = roof.ceiling == TR5_NO_HEIGHT ? TR5_NO_HEIGHT : roof.ceiling - p->y;
    if (quad == 0)
        p->z += 4;
    else if (quad == 1)
        p->x += 4;
    else if (quad == 2)
        p->z -= 4;
    else
        p->x -= 4;
    p->move_angle = p->yaw;
    Tr5Contact c = tr5_contact_radius(w, p, old, 762, 32512, -384, 0, 0, p->state == 10 ? 100 : 102);
    *out = c;
    if (!(input & TR5_ACTION) || p->health <= 0 || c.front.floor > 0) {
        tr5_set_animation(w, p, 28);
        p->frame += 9;
        p->x += c.sx;
        p->z += c.sz;
        p->y += tr5_frame_bound(w, p, 3);
        p->gravity = 1;
        p->speed = 2;
        p->fall = 1;
        p->gun_status = 0;
        return 0;
    }
    int delta = c.front.floor - tr5_frame_bound(w, p, 2);
    p->move_angle = (int16_t)facing;
    int side = (int16_t)(facing - p->yaw), radius = p->state == 10 ? 100 : 102;
    Tr5Player front = *p;
    Tr5Query centre_room = tr5_query(w, p->room, p->x, p->y - 922, p->z);
    front.room = (int16_t)centre_room.room;
    Tr5Query front_room = tr5_ahead_query(w, &front, p->yaw, radius, 922);
    front.room = (int16_t)front_room.room;
    const int corners[4][4] = {{-1, 1, 1, 1}, {1, 1, 1, -1}, {1, -1, -1, -1}, {-1, -1, -1, 1}};
    Tr5Sample left2 =
        sample(w, &front, p->x + corners[quad & 3][0] * radius, p->z + corners[quad & 3][1] * radius, 762);
    Tr5Sample right2 =
        sample(w, &front, p->x + corners[quad & 3][2] * radius, p->z + corners[quad & 3][3] * radius, 762);
    out->left = left2;
    out->right = right2;
    int uneven = abs(left2.floor - right2.floor) >= 60 && ((side == -16384 && left2.floor != c.front.floor) ||
                                                           (side == 16384 && right2.floor != c.front.floor));
    if (c.mid.ceiling >= 0 || c.type != 1 || near_floor || uneven || ahead_ceiling > -950 ||
        abs(delta) > 60) {
        p->x = old->x;
        p->y = old->y;
        p->z = old->z;
        if (p->state == 30 || p->state == 31) {
            tr5_set_animation(w, p, 96);
            p->frame += 21;
        }
        return 1;
    }
    if (quad == 0 || quad == 2)
        p->z += c.sz;
    else
        p->x += c.sx;
    p->y += delta;
    return 0;
}
/* Ordinary hanging branch of root 44a190. The second right sample starts
   in the room reached by the centre and front queries. */
static int hang_corner_test(const Tr5Motion *w, Tr5Player *p, const Tr5Player *old, Tr5Contact *c) {
    Tr5Query q = tr5_ahead_query(w, p, p->move_angle, 100, 762);
    if ((int16_t)(q.floor == TR5_NO_HEIGHT ? TR5_NO_HEIGHT : q.floor - p->y) < 200)
        return 0;
    int quad = (uint16_t)(p->yaw + 8192) >> 14;
    if (quad == 0)
        p->z += 4;
    else if (quad == 1)
        p->x += 4;
    else if (quad == 2)
        p->z -= 4;
    else
        p->x -= 4;
    p->move_angle = p->yaw;
    *c = tr5_contact_radius(w, p, old, 762, 32512, -512, 0, 0, 100);
    Tr5Player front = *p;
    front.room = (int16_t)tr5_query(w, p->room, p->x, p->y - 922, p->z).room;
    front.room = (int16_t)tr5_ahead_query(w, &front, p->yaw, 100, 922).room;
    const int right[4][2] = {{100, 100}, {100, -100}, {-100, -100}, {-100, 100}};
    Tr5Sample r = sample(w, &front, p->x + right[quad][0], p->z + right[quad][1], 762);
    return c->mid.ceiling < 0 && c->type == 1 && abs(c->front.floor - r.floor) < 60;
}
/* PC 44a2b0 (left), 449cc0 (right). Both use the same tile transforms
   with the quadrant shifted by one for a left turn. */
static int hang_corner(const Tr5Motion *w, Tr5Player *p, const Tr5Player *old, Tr5Contact *c, int left) {
    if (p->animation != 96)
        return 0;
    int x = p->x, z = p->z, quad = (uint16_t)(p->yaw + 8192) >> 14, front = c->front.floor, tx, tz;
    int turn = left ? -16384 : 16384;
    int transform = (quad + (left ? 3 : 0)) & 3;
    Tr5Player test = *p;
    if (transform == 0 || transform == 2) {
        int t = (z ^ x) & 1023;
        tx = x ^ t;
        tz = z ^ t;
    } else {
        tx = (x & ~1023) - (z & 1023) + 1024;
        tz = (z & ~1023) - (x & 1023) + 1024;
    }
    w->hang_corner[0] = tx;
    w->hang_corner[1] = tz;
    test.x = tx;
    test.z = tz;
    test.yaw = (int16_t)(p->yaw + turn);
    int result = hang_corner_test(w, &test, old, c);
    p->move_angle = p->yaw;
    if (result && abs(front - c->front.floor) <= 60)
        return -1;
    Tr5Query q = tr5_ahead_query(w, p, p->yaw + turn, 116, 762);
    if ((int16_t)(q.floor == TR5_NO_HEIGHT ? TR5_NO_HEIGHT : q.floor - p->y) < 0)
        return 0;
    if (transform == 1) {
        int t = (z ^ x) & 1023;
        tx = (x + 1024) ^ t;
        tz = (z ^ t) - 1024;
    } else if (transform == 3) {
        int t = (z ^ x) & 1023;
        tx = (x ^ t) - 1024;
        tz = (z + 1024) ^ t;
    } else {
        int d = transform == 0 ? 1024 : -1024;
        tx = ((x + d) & ~1023) - (z & 1023) + 1024;
        tz = ((z + d) & ~1023) - (x & 1023) + 1024;
    }
    w->hang_corner[0] = tx;
    w->hang_corner[1] = tz;
    test = *p;
    test.x = tx;
    test.z = tz;
    test.yaw = (int16_t)(p->yaw - turn);
    result = hang_corner_test(w, &test, old, c);
    if (!result || abs(front - c->front.floor) > 60)
        return 0;
    int offset = ((quad & 1 ? z : x) & 1023) - 512;
    if (quad == 1 || quad == 2)
        offset = -offset;
    if (left ? offset > 0 : offset < 0)
        return 0;
    return 1;
}
static int traversal_collision(const Tr5Motion *w, Tr5Player *p, const Tr5Player *old, unsigned input) {
    if (p->state >= 56 && p->state <= 61) {
        ladder_collision(w, p, old, input);
        return 1;
    }
    if (p->state == 10 && tr5_ladder_face(w, p) && (input & TR5_ACTION) && p->health > 0) {
        align_wall(p, ((uint16_t)p->yaw >> 14) >= 2 ? 101 : 100);
        p->move_angle = p->yaw;
        if (p->animation == 96 && p->frame == w->animations[96].base + 21)
            p->goal = 56;
        return 1;
    }
    /* 444620. The crawl-out animation drops onto the lip on frame 302. */
    if (p->state == 88) {
        if (p->animation == 302) {
            p->fall = 512;
            p->y += 255;
            p->move_angle = p->yaw;
            Tr5Contact edge = tr5_contact(w, p, old, 870, 32512, -384, 192, 1);
            if (edge.front.floor != TR5_NO_HEIGHT && abs(edge.left.floor - edge.right.floor) < 60) {
                tr5_set_animation(w, p, 96);
                p->y += edge.front.floor - tr5_frame_bound(w, p, 2);
                tr5_shift_player(p, &edge);
                p->gravity = p->fall = p->gun_status = 1;
                p->speed = 2;
            }
        }
        return 1;
    }
    if (p->state == 19 || p->state == 54 || p->state == 87) {
        p->move_angle = p->yaw;
        return 1;
    }
    if (p->state != 10 && p->state != 30 && p->state != 31)
        return 0;
    int state = p->state;
    p->gravity = 0;
    p->fall = 0;
    p->move_angle = (int16_t)(p->yaw + (state == 30 ? -16384 : state == 31 ? 16384 : 0));
    Tr5Contact c = {0};
    if (state == 30 || state == 31) {
        hang_adjust(w, p, old, input, &c);
        p->move_angle = (int16_t)(p->yaw + (state == 30 ? -16384 : 16384));
        return 1;
    }
    if (p->animation == 96 && p->frame == w->animations[96].base + 21) {
        if (input & (TR5_LEFT | TR5_STEP_LEFT | TR5_RIGHT | TR5_STEP_RIGHT)) {
            int left = (input & (TR5_LEFT | TR5_STEP_LEFT)) != 0;
            Tr5Player test = *p, previous = *p;
            test.move_angle = (int16_t)(test.yaw + (left ? -16384 : 16384));
            test.x += mul_shift(tr5_sin(w, test.move_angle), 16, 14);
            test.z += mul_shift(tr5_cos(w, test.move_angle), 16, 14);
            int failed = hang_adjust(w, &test, &previous, input, &c);
            p->y = test.y;
            p->move_angle = (int16_t)(p->yaw + (left ? -16384 : 16384));
            if (!failed) {
                p->goal = (int16_t)(left ? 30 : 31);
                return 1;
            }
            int corner = hang_corner(w, p, old, &c, left);
            if (corner) {
                p->goal = (int16_t)((corner > 0 ? 108 : 110) - left);
                return 1;
            }
        }
    }
    p->move_angle = p->yaw;
    hang_adjust(w, p, old, input, &c);
    if (p->animation == 96 && p->frame == w->animations[96].base + 21) {
        if ((input & TR5_FORWARD) && c.front.floor > -850 && c.front.floor < -650 &&
            abs(c.left.floor - c.right.floor) < 60) {
            /* 449a23..449afb. A low opening allows a crouched pull-up. */
            int clearance = c.front.floor - c.front.ceiling;
            if (clearance > c.front.floor - c.left.ceiling)
                clearance = c.front.floor - c.left.ceiling;
            if (clearance > c.front.floor - c.right.ceiling)
                clearance = c.front.floor - c.right.ceiling;
            if (clearance >= 0 && (input & TR5_WALK))
                p->goal = 54;
            else if (clearance >= 0 && !(input & TR5_CROUCH))
                p->goal = 19;
            else if (clearance >= -256)
                p->goal = 87;
        }
    }
    return 1;
}

void tr5_player_collision(const Tr5Motion *w, Tr5Player *p, const Tr5Player *old, unsigned input) {
    if ((p->state >= 119 && p->state <= 125) || p->state == 127) {
        p->move_angle = p->yaw;
        return;
    }
    if (p->state == 93 || p->state == 94 || p->state == 97 || p->state == 117)
        return;
    if (p->state == 89 || p->state == 104 || p->state == 126 ||
        (p->state >= 107 && p->state <= 110)) { /* 44d110 queries contact without applying a displacement. */
        p->move_angle = p->yaw;
        (void)tr5_contact(w, p, old, 762, 384, -384, 0, 5);
        return;
    }
    if (p->state == 39 || p->state == 40 || p->state == 41 || p->state == 98) {
        p->move_angle = p->yaw;
        return;
    }
    if (traversal_collision(w, p, old, input))
        return;
    if (extra_ground_collision(w, p, old, input))
        return;
    int state = p->state;
    if (state != 15 && state != 9)
        p->move_angle = p->yaw;
    if (state == 25 || state == 26 || state == 27 || state == 29) { /* 44cab0 / 44caf0 -> 44d180 */
        p->move_angle = (int16_t)(p->yaw + (state == 26 ? 16384 : state == 27 ? -16384 : 32768));
        Tr5Contact c = tr5_contact(w, p, old, 762, 32512, -384, 192, 0);
        jump_deflect(w, p, &c);
        if (c.mid.floor <= 0 && p->fall > 0) {
            p->goal = landing_damage(p) ? 8 : 2;
            p->fall = 0;
            p->gravity = 0;
            if (c.mid.floor != TR5_NO_HEIGHT)
                p->y += c.mid.floor;
        }
        return;
    }
    if (state == 8) {
        Tr5Contact c = tr5_contact_radius(w, p, old, 762, 384, -384, 0, 0, 400);
        tr5_shift_player(p, &c);
        p->health = p->air = -1;
        if (c.mid.floor != TR5_NO_HEIGHT)
            p->y += c.mid.floor;
        return;
    }
    if (state == 65) {
        Tr5Contact c = tr5_contact(w, p, old, 762, 32512, -384, 0, 1);
        if (ceiling_stop(w, p, old, &c) || try_vault(w, p, &c, input))
            return;
        if (edge_deflect(p, &c)) {
            p->roll = 0;
            if ((c.front.type == 0 || c.front.type == 4) && c.front.floor < -640) {
                p->state = 12;
                if (p->frame >= 0 && p->frame <= 21) {
                    tr5_animation_only(w, p, p->frame <= 9 ? 53 : 54);
                    return;
                }
            }
            collide_stop(w, p, old, input);
        }
        if (c.mid.floor >= -384 && c.mid.floor < -128)
            tr5_animation_only(w, p, p->frame >= 3 && p->frame <= 14 ? 56 : 55);
        if (c.mid.floor != TR5_NO_HEIGHT)
            p->y += c.mid.floor >= 50 ? 50 : c.mid.floor;
        return;
    }
    if (state == 12) {
        Tr5Contact c = tr5_contact(w, p, old, 762, 384, -384, 0, 5);
        tr5_shift_player(p, &c);
        if (c.mid.floor >= -256 && c.mid.floor <= 256)
            p->y += c.mid.floor;
        return;
    }
    if (state == 15) {
        p->gravity = 0;
        p->fall = 0;
        Tr5Contact c = tr5_contact(w, p, old, 762, 32512, -32512, 0, 0);
        if (fallen(w, p, &c, 384))
            return;
        if (c.mid.ceiling > -100) {
            tr5_set_animation(w, p, 11);
            p->speed = 0;
            p->x = old->x;
            p->y = old->y;
            p->z = old->z;
        }
        if (c.mid.floor > -256 && c.mid.floor < 256)
            p->y += c.mid.floor;
        return;
    }
    if (state == 3 || state == 28 || state == 9 || state == 11) {
        if (state == 11)
            p->gravity = 1;
        if (state != 9 && p->speed < 0)
            p->move_angle = (int16_t)(p->yaw + 32768);
        Tr5Contact c = tr5_contact(w, p, old, state == 28 ? 870 : 762, 32512, state == 11 ? 0 : -384, 192, 0);
        if ((state == 28 || state == 11) && grab_ledge(w, p, &c, input, state == 28))
            return;
        if (state == 28) {
            tr5_shift_player(p, &c);
            if (c.type == 32 || c.type == 8 || c.type == 16 || c.mid.ceiling >= 0)
                p->fall = 1;
            if (c.type)
                p->speed = (int16_t)(p->speed > 0 ? 2 : -2);
            else if (p->fall < -70) {
                if ((input & TR5_FORWARD) && p->speed < 5)
                    p->speed++;
                else if ((input & TR5_BACK) && p->speed > -5)
                    p->speed -= 2;
            }
        } else if (state == 9 || state == 11) {
            if (c.type == 1 || c.type == 16)
                tr5_shift_player(p, &c);
            else
                jump_deflect(w, p, &c);
        } else {
            jump_deflect(w, p, &c);
            if (p->speed < 0)
                p->move_angle = p->yaw;
        }
        if (state == 9) {
            p->gravity = 1;
            if (c.mid.floor <= 0) {
                if (landing_damage(p))
                    p->goal = 8;
                else {
                    tr5_animation_only(w, p, 24);
                    p->state = p->goal = 2;
                }
                p->fall = 0;
                p->gravity = 0;
                if (c.mid.floor != TR5_NO_HEIGHT)
                    p->y += c.mid.floor;
            }
            return;
        }
        if (state == 11) {
            c = tr5_contact(w, p, old, 762, 32512, 0, 192, 0);
            tr5_shift_player(p, &c);
            if (c.mid.floor <= 0 && p->fall > 0) {
                p->goal = landing_damage(p) ? 8 : 2;
                if (p->goal == 8)
                    return;
                p->fall = 0;
                p->gravity = 0;
                if (c.mid.floor != TR5_NO_HEIGHT)
                    p->y += c.mid.floor;
            }
            return;
        }
        if (c.mid.floor <= 0 && p->fall > 0) {
            p->goal = landing_damage(p)                                             ? 8
                      : state != 28 && (input & TR5_FORWARD) && !(input & TR5_WALK) ? 1
                                                                                    : 2;
            p->fall = 0;
            p->gravity = 0;
            if (c.mid.floor != TR5_NO_HEIGHT)
                p->y += c.mid.floor;
            if (state != 28) {
                p->speed = 0; /* TR5 0x448c2c lands without advancing animation again. */
            }
        }
        return;
    }
    if (state == 24 || state == 32) {
        p->move_angle = (int16_t)(p->yaw + (state == 32 ? 32768 : 0));
        Tr5Contact c = tr5_contact(w, p, old, 762, 32512, -512, 0, 0);
        if (ceiling_stop(w, p, old, &c))
            return;
        edge_deflect(p, &c);
        if (c.mid.floor > 200) {
            tr5_set_animation(w, p, state == 24 ? 34 : 93);
            p->gravity = 1;
            p->fall = 0;
            return;
        }
        slide(w, p, &c);
        p->y += c.mid.floor;
        if (abs(c.tilt_x) <= 2 && abs(c.tilt_z) <= 2)
            p->goal = 2;
        return;
    }
    int walking = state == 0, running = state == 1, turning = state == 6 || state == 7;
    p->gravity = 0;
    p->fall = 0;
    Tr5Contact c = tr5_contact(w, p, old, 762, running ? 32512 : 384, -384, 0,
                               walking   ? 13
                               : running ? 1
                                         : 5);
    if (ceiling_stop(w, p, old, &c))
        return;
    if (walking || running) {
        if (try_vault(w, p, &c, input))
            return;
        if (edge_deflect(p, &c)) {
            if (walking) {
                if (p->frame >= 29 && p->frame <= 47)
                    tr5_animation_only(w, p, 3);
                else if ((p->frame >= 22 && p->frame <= 28) || (p->frame >= 48 && p->frame <= 57))
                    tr5_animation_only(w, p, 2);
                else
                    collide_stop(w, p, old, input);
            } else {
                p->roll = 0;
                int x = p->x + mul_shift(tr5_sin(w, p->yaw), 256, 14),
                    z = p->z + mul_shift(tr5_cos(w, p->yaw), 256, 14);
                Tr5Query wall = tr5_query(w, p->room, x, p->y - 640, z);
                if (p->animation != 6 &&
                    (!wall.valid || wall.floor < p->y - 640 || wall.ceiling > p->y - 640)) {
                    p->state = 12;
                    if (p->frame >= 0 && p->frame <= 21) {
                        int a = p->frame < 10 ? 53 : 54;
                        tr5_animation_only(w, p, a);
                        return;
                    }
                }
                collide_stop(w, p, old, input);
            }
        }
    }
    if (fallen(w, p, &c, turning ? 100 : 384))
        return;
    if (walking && c.mid.floor > 128) {
        if (c.front.floor != TR5_NO_HEIGHT && c.front.floor > 128)
            tr5_animation_only(w, p, p->frame >= 28 && p->frame <= 45 ? 59 : 60);
        else
            c.mid.floor = 0;
    }
    if ((walking || running) && c.mid.floor >= -384 && c.mid.floor < -128) {
        if (c.front.floor >= -384 && c.front.floor < -128)
            tr5_animation_only(w, p,
                               walking ? (p->frame >= 27 && p->frame <= 44 ? 58 : 57)
                                       : (p->frame >= 3 && p->frame <= 14 ? 56 : 55));
        else
            c.mid.floor = 0;
    }
    if (slide(w, p, &c))
        return;
    if (state == 24 || state == 32)
        p->goal = 2;
    if (!walking && !running && !turning)
        tr5_shift_player(p, &c);
    if (c.mid.floor != TR5_NO_HEIGHT)
        p->y += running && c.mid.floor >= 50 ? 50 : c.mid.floor;
}
