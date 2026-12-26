#include "tr5_director.h"
#include "../objects/tr5_objects_internal.h"
#include "../ai/tr5_creature.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>

_Static_assert(sizeof(Tr4FlyRecord) == 40, "TRC flyby stride");
int tr5_director_init(Tr5Director *d, const Tr5World *level, const char *path) {
    if (level->flybys.count > 65535)
        return 0;
    d->count = (int)level->flybys.count;
    if (d->count) {
        size_t size = d->count * sizeof *d->records;
        d->records = malloc(size);
        if (!d->records)
            return 0;
        memcpy(d->records, level->flybys.data, size);
    }
    if (!path)
        return 1;
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    long n = fseek(f, 0, SEEK_END) ? 0 : ftell(f);
    rewind(f);
    if (n > 0 && n <= 128 * 1024 * 1024)
        d->archive = malloc(n);
    if (d->archive && fread(d->archive, 1, n, f) == (size_t)n)
        d->bytes = n;
    fclose(f);
    return d->bytes != 0;
}
void tr5_director_free(Tr5Director *d) {
    free(d->archive);
    free(d->records);
    memset(d, 0, sizeof *d);
}
/* 47a9d0. All the Rome paths cut in and restore the chase view.
   Wrap the initial spline back to the first camera when a path has fewer than three cameras. */
static void start_path(Tr5Director *d, int sequence, const Tr5Camera *camera) {
    Tr4TitleCamera *c = &d->path;
    int first = -1, last = -1;
    for (int k = 0; k < d->count; k++)
        if (d->records[k].sequence == sequence) {
            if (first < 0)
                first = k;
            last = k;
        }
    if (first < 0)
        return;
    unsigned flags = d->records[first].flags;
    if (!(flags & 0x40))
        return;
    *c = (Tr4TitleCamera){.sequence = sequence,
                          .first = first,
                          .last = last,
                          .current = first < last ? first + 1 : first,
                          .pending = !!(flags & 0x4000)};
    for (int k = 0; k < 4; k++) {
        int j = first + (k ? k - 1 : 0);
        c->knots[k] = j > last ? first : j;
    }
    /* 47aef2. For a smooth entrance the first two knots hold the chase view. */
    if (!(flags & 1)) {
        c->current = first;
        c->knots[0] = c->knots[1] = -1;
        c->knots[2] = first;
        c->knots[3] = first < last ? first + 1 : first;
        c->returning = (Tr4FlyRecord){.eye = {camera->pos.x, camera->pos.y, camera->pos.z},
                                      .target = {camera->target.x, camera->target.y, camera->target.z},
                                      .fov = 0x38e0,
                                      .speed = d->records[first].speed};
    }
    d->flying = 1;
    d->locked = !!(flags & 0x400);
}
static void camera_trigger(Tr5Director *d, Tr5Motion *w, Tr5Player *p) {
    if (!d->path.pending || d->path.knots[1] < 0)
        return;
    d->path.pending = 0;
    int *v = d->view;
    Tr5Query q = tr5_query(w, d->records[d->path.knots[1]].room, v[0], v[1], v[2]);
    if (q.valid)
        tr5_trigger_heavy(w, p, tr5_floor_data(w, &w->rooms[q.room].sectors[q.sector], v[0], v[2]), 0);
}
/* 47b74e. Interpolate the shake amplitude by remaining distance. */
static int distance3(const int *a, const int *b) {
    double dx = (double)a[0] - b[0], dy = (double)a[1] - b[1], dz = (double)a[2] - b[2];
    return (int)sqrt(dx * dx + dy * dy + dz * dz);
}
static void path_shake(Tr5Director *d, Tr5Motion *w) {
    Tr4TitleCamera *c = &d->path;
    if (c->current <= c->first)
        return;
    const Tr4FlyRecord *end = d->records + c->current, *start = end - 1;
    if (!(start->flags & 0x100) || c->current == c->first + 1)
        return;
    int length = distance3(start->eye, end->eye), left = distance3(d->view, end->eye);
    if (left >= length)
        return;
    int a = start->timer == -1 ? 0 : start->timer * 8, b = end->timer == -1 ? 0 : end->timer * 8;
    int width = a + (b - a) * (length - left) / length;
    if (width > 0)
        for (int k = 0; k < 3; k++)
            d->view[k] += tr5_random_control(w) % width - width / 2;
}
static void path_tick(Tr5Director *d, Tr5Motion *w, Tr5Player *p, unsigned input) {
    Tr4TitleCamera *c = &d->path;
    Tr4FlyRecord *r = d->records;
    if ((input & TR5_LOOK) && !(r[c->first].flags & 0x200)) {
        d->flying = d->locked = 0;
        return;
    }
    /* 47b749 ignores roll. 47b93e compares against 65536 minus speed. */
    for (int channel = 0; channel < 9; channel++) {
        int32_t a[4];
        for (int k = 0; k < 4; k++) {
            const Tr4FlyRecord *v = c->knots[k] < 0 ? &c->returning : r + c->knots[k];
            a[k] = channel < 3    ? v->eye[channel]
                   : channel < 6  ? v->target[channel - 3]
                   : channel == 6 ? v->fov
                   : channel == 8 ? v->speed
                                  : 0;
        }
        d->view[channel] = tr4_spline(c->progress, a);
    }
    path_shake(d, w);
    camera_trigger(d, w, p);
    int speed = d->view[8];
    if (speed <= 0) {
        d->locked = d->flying = 0;
        return;
    }
    c->progress += speed;
    if (c->progress <= 65536 - speed)
        return;
    c->progress = 0;
    const Tr4FlyRecord *next = r + c->current;
    c->pending = !!(next->flags & 0x4000);
    if (next->flags & 0x800)
        d->locked = 0;
    if (next->flags & 0x400)
        d->locked = 1;
    int k = 0, index = c->current - 1;
    if (next->flags & 0x80) {
        index = c->first + (next->timer & 15);
        if (index > c->last)
            index = c->last;
        c->current = index;
        c->knots[k++] = index;
    }
    if (++c->current > c->last) {
        camera_trigger(d, w, p);
        d->locked = d->flying = 0;
    } else
        for (; k < 4; k++) {
            c->knots[k] = index < c->first ? -1 : index;
            if (index < c->last)
                index++;
        }
}
/* 421480 and Rome's frame callbacks at 4253b0, 425540, 426410 and 4261e0. */
static void clip_frame(Tr5Director *d, Tr5Motion *w) {
    Tr5Objects *o = w->objects;
    TrCutClip *c = &d->clip;
    int t = c->frame;
    /* PC 4214b8 / 421eda. The kitchen trigger specifies two quarter turns. */
    int kitchen = c->id == 2;
    for (int k = 0; k < 3; k++) {
        int scale = kitchen && k != 1 ? -2 : 2;
        d->view[k] = c->origin[k] + scale * c->camera.nodes[1].value[k];
        d->view[k + 3] = c->origin[k] + scale * c->camera.nodes[0].value[k];
    }
    d->view[6] = 0x2ce0;
    const TrCutTrack *lara = c->actors;
    if (lara->object == 0 && lara->count == 16) {
        const int16_t *v = lara->nodes[0].value;
        int scale = kitchen ? -3 : 3;
        d->actor.x = c->origin[0] + scale * v[0];
        d->actor.y = c->origin[1] + 3 * v[1];
        d->actor.z = c->origin[2] + scale * v[2];
        int16_t angles[45];
        for (int j = 0; j < 15; j++)
            memcpy(angles + 3 * j, lara->nodes[j + 1].value, 3 * sizeof(int16_t));
        if (kitchen)
            angles[1] = (angles[1] + 512) & 1023;
        if (tr5_clip_pose(w, angles, d->pose))
            tr5_hair_pose_tick(w, &d->actor, &d->hair, d->pose);
    }
    uint32_t *m = d->masks;
    /* PC 4258f0 / 425940. The two guards and the captain enter and
       leave independently. Lara disappears when the camera cuts away. */
    if (c->id == 40) {
        /* 427c10 / 427c50. The suit is actor 1 in this clip. */
        m[0] = 0;
        if (t >= 750)
            m[1] |= 0x80000000u;
        else
            m[1] &= 0x7fffffffu;
    } else if (c->id == 15) {
        m[0] = t < 144 ? UINT32_MAX : 0;
        m[1] = t < 2175 ? UINT32_MAX : 0;
        m[2] = t >= 436 ? UINT32_MAX : 0;
        m[4] = (t >= 151 && t < 1796) || t >= 2330 ? UINT32_MAX : 0;
    } else if (c->id == 5) {
        /* 426890 swaps the hips for the suit and hides the upper body. */
        if (t >= 542)
            m[0] = 0x81ff01ffu;
    } else if (c->id == 7) {
        m[0] = ((t >= 301 && t < 512) || (t >= 639 && t < 692) || (t >= 781 && t < 1084)) ? 0 : UINT32_MAX;
        m[1] = t < 1191 ? UINT32_MAX : 0;
        m[2] = m[3] = t >= 1150 && t < 1191 ? 0 : t < 550 ? 0xf00 : UINT32_MAX;
        m[4] = t >= 1150 && t < 1191 ? 0 : 0xf00;
    } else if (c->id == 8)
        m[0] = t >= 332 && t < 421 ? 0 : UINT32_MAX;
    else if (c->id == 16) {
        m[1] = t < 410 ? 0 : UINT32_MAX;
        m[0] = t >= 2500 && t < 2797 ? 0 : UINT32_MAX;
    } else if (c->id == 17) {
        if (t == 330)
            for (unsigned j = 0; j < o->nitems; j++)
                if (o->items[j].object == 434) {
                    o->items[j].mesh_bits = (o->items[j].mesh_bits & ~2u) | 4;
                    break;
                }
        if (t == 705)
            m[0] = 0;
        /* The Base, 4235c0, 424820 and 424a90. */
    } else if (c->id == 27) {
        m[0] = t >= 74 && t < 124 ? 0 : UINT32_MAX;
        m[1] = t < 801 ? UINT32_MAX : 0;
        m[5] = t >= 1301 ? UINT32_MAX : 0;
        if (t == 1301)
            tr5_flip(w, 1);
    } else if (c->id == 22) {
        m[0] = t >= 583 && t < 765 ? 0 : UINT32_MAX;
        if (t == 1299)
            tr5_flip(w, 3);
    } else if (c->id == 25) {
        m[6] = t >= 1485 && t < 1622 ? UINT32_MAX : 0;
        m[1] = m[2] = m[6] || t >= 1822 ? UINT32_MAX : 0;
        m[3] = m[4] = (t >= 176 && t < 1622) || t >= 1822 ? UINT32_MAX : 0;
        m[5] = t < 1622 ? UINT32_MAX : 0;
        m[0] = t < 176 || (t >= 1622 && t < 1822) ? UINT32_MAX : 0;
    }
}
static void begin_clip(Tr5Director *d, Tr5Objects *o, int id) {
    if (!d->archive || d->phase ||
        !((o->script.file_id == 1 && (id == 16 || id == 17)) ||
          (o->script.file_id == 2 && (id == 7 || id == 8)) || (o->script.file_id == 3 && id == 41) ||
          (o->script.file_id == 4 && (id == 22 || id == 25 || id == 27)) ||
          (o->script.file_id == 5 && (id == 2 || id == 5 || id == 15)) ||
          (o->script.file_id == 6 && id == 40)))
        return;
    if (!tr_cut_open_record(&d->clip, d->archive, d->bytes, id, 41))
        return;
    o->played_clips |= UINT64_C(1) << id;
    d->actor = (Tr5Player){0};
    d->hair = (Tr5Hair){0};
    d->phase = 1;
    d->flying = 0;
    d->locked = 1;
    memset(d->masks, 255, sizeof d->masks);
}
/* 4234b0 / 423530. Substitute actors for their world counterparts. */
static void crane_actors(Tr5Objects *o, int filming) {
    for (unsigned j = 0; j < o->nitems; j++) {
        Tr5Item *i = o->items + j;
        if (i->object == 424 || i->object == 446 || i->object == 142 || i->object == 422)
            i->hidden = filming || i->object == 422;
        if (!filming && i->object == 424) {
            i->flags &= ~0x3e00;
            i->active = 0;
        }
    }
}
static void finish_clip(Tr5Director *d, Tr5Motion *w, Tr5Player *p, Tr5Camera *camera) {
    Tr5Objects *o = w->objects;
    int id = d->clip.id;
    /* 42123d, 4258d0, 4254f0. */
    /* 423df0 and 421195 restore the unconscious chef and centre Lara. */
    if (id == 2) {
        p->x = d->clip.origin[0];
        p->y = d->clip.origin[1];
        p->z = d->clip.origin[2];
        p->yaw = -32768;
        for (unsigned j = 0; j < o->nitems; ++j) {
            Tr5Item *i = o->items + j;
            if (i->object != TR5_CHEF || !i->hidden || i->status != 3)
                continue;
            tr5_creature_animation(w, i, 11, 6);
            i->pose.frame = w->animations[i->pose.animation].end;
            i->pose.health = 0;
            memset(i->aim, 0, sizeof i->aim);
            i->hidden = i->collidable = 0;
            i->status = 2;
        }
    }
    if (id == 16) {
        o->inventory[221] = 0;
        o->finished = 1;
    }
    if (id == 17)
        o->inventory[220] = 0;
    if (id == 7 || id == 8) {
        /* 426570 / 426270 hand control back to the actual level actors. */
        for (unsigned j = 0; j < o->nitems; j++) {
            Tr5Item *i = &o->items[j];
            if (i->object != (id == 7 ? TR5_SERPENT : TR5_GUNMAN))
                continue;
            if (id == 8)
                tr5_set_animation(w, &i->pose, o->object_animations[TR5_GUNMAN]);
            i->flags |= 0x100;
            i->hidden = 0;
            i->active = i->status = 1;
            tr5_creature_enable(o, i, 1);
        }
    }
    if (id == 5 || id == 22)
        o->finished = 1;
    if (id == 27)
        crane_actors(o, 0);
    if (id == 25) {
        for (unsigned j = 0; j < o->nitems; j++)
            if (o->items[j].object == 426)
                o->items[j].hidden = 1;
    }
    if (id == 7 || id == 8 || id == 15 || id == 25 || id == 27 || id == 40) {
        if (id == 40) {
            /* 427ea0 restores the swimmer with the Spear and a leaking suit. */
            o->inventory[220] = 1;
            p->x = 0x7561;
            p->y = 0x44af;
            p->z = 0x110a2;
            p->yaw = (int16_t)0xca76;
            p->turn = 0;
            p->suit.leaking = 1;
            p->suit.stress = 80;
            p->water_status = 1;
        } else if (id == 15) {
            /* PC 425a20 restores the two props and returns Lara to the duct. */
            for (unsigned j = 0; j < o->nitems; ++j) {
                Tr5Item *i = o->items + j;
                if (i->object == 420 || i->object == 422)
                    i->hidden = 0;
            }
            p->x = 0xf200;
            p->y = -1792;
            p->z = 0xda00;
            p->yaw = -32768;
        } else if (id == 25 || id == 27) {
            p->x = id == 27 ? 0xe4af : 0x5979;
            p->y = id == 27 ? -4096 : -4608;
            p->z = id == 27 ? 0x889c : 0xb167;
            p->yaw = (int16_t)(id == 27 ? 0xc000 : 0xbea6);
        } else {
            p->x = id == 7 ? 0xde0e : 0xda00;
            p->y = 0;
            p->z = id == 7 ? 0x696a : 0x7600;
            p->yaw = (int16_t)(id == 7 ? 0xc400 : 0x8000);
        }
        p->pitch = p->roll = p->head_pitch = p->head_yaw = p->torso_pitch = p->torso_yaw = 0;
        p->gravity = p->speed = p->fall = p->gun_status = 0;
        tr5_set_animation(w, p, id == 40 ? 108 : 11);
        p->state = p->goal = id == 40 ? 13 : 2;
        if (id == 40)
            p->pitch = 0x442;
        for (unsigned j = 0; j < w->nr; j++) {
            const Tr5Room *r = w->rooms + j;
            if (p->x < r->x + 1024 || p->z < r->z + 1024 || p->x >= r->x + ((int)r->nx - 1) * 1024 ||
                p->z >= r->z + ((int)r->nz - 1) * 1024)
                continue;
            Tr5Query q = tr5_query(w, j, p->x, p->y - 381, p->z);
            if (q.valid && q.ceiling < p->y && q.floor >= p->y) {
                p->room = q.room;
                break;
            }
        }
    }
    d->phase = d->locked = 0;
    tr5_camera_reset(w, p, camera);
}
void tr5_director_tick(Tr5Director *d, Tr5Motion *w, Tr5Player *p, Tr5Camera *camera, unsigned input) {
    Tr5Objects *o = w->objects;
    unsigned fly = o->fly_request, cut = o->cut_request;
    o->fly_request = o->cut_request = 0;
    if (fly == 257)
        d->locked = d->flying = 0;
    else if (fly && !d->phase && !d->flying) {
        start_path(d, (int)fly - 1, camera);
        d->health = p->health;
        d->air = p->air;
    }
    /* 47b295 restores health and air each tick while input is locked. */
    if (d->flying && d->locked) {
        p->health = d->health;
        p->air = d->air;
    }
    if (d->flying)
        path_tick(d, w, p, input);
    if (!cut)
        cut = o->cut_request;
    if (cut) {
        begin_clip(d, o, cut);
        d->actor.room = p->room;
        d->actor.holster = p->holster;
    }
    if (d->phase == 1 || d->phase == 3) {
        if (d->phase == 3 && d->clip.frame + 1 < d->clip.frames && tr_cut_advance(&d->clip))
            clip_frame(d, w);
        d->fade += 16;
        if (d->fade >= 255) {
            d->fade = 255;
            if (d->phase == 3)
                finish_clip(d, w, p, camera);
            else {
                d->phase = 2;
                /* PC 422bb5 / 423cc0 replace the working actor for clip 2. */
                if (d->clip.id == 2) {
                    /* 433040 swaps mesh 10 for the crowbar hand during the take. */
                    d->actor.hand_objects[0] = 28;
                    d->clip.origin[0] = (p->x & ~1023) + 512;
                    d->clip.origin[1] = p->y;
                    d->clip.origin[2] = (p->z & ~1023) + 512;
                    for (unsigned j = 0; j < o->nitems; ++j) {
                        Tr5Item *i = o->items + j;
                        if (i->object != TR5_CHEF || !i->creature_active)
                            continue;
                        tr5_creature_release(o, i);
                        i->hidden = 1;
                        i->status = 3;
                        i->active = 0;
                        d->clip.actors[1].object = TR5_CHEF;
                    }
                }
                if (d->clip.id == 5) {
                    /* 426810 replaces the world props with CUTSEQ actors. */
                    for (unsigned j = 0; j < o->nitems; ++j) {
                        Tr5Item *i = o->items + j;
                        int obj = i->object;
                        if (obj == 434 || obj == 435 || obj == 446 || obj == 290 ||
                            obj == 252 || obj == 253 || obj == 244 || obj == 245)
                            i->hidden = 1;
                    }
                }
                if (d->clip.id == 15)
                    for (unsigned j = 0; j < o->nitems; ++j) {
                        Tr5Item *i = o->items + j;
                        if (i->object == 420 || i->object == 422)
                            i->hidden = 1;
                    }
                if (d->clip.id == 40)
                    for (unsigned j = 0; j < o->nitems; ++j)
                        if (o->items[j].object == 418)
                            o->items[j].hidden = 1;
                if (d->clip.id == 27)
                    crane_actors(o, 1);
                if (d->clip.id == 7)
                    for (unsigned j = 0; j < o->nitems; j++) {
                        Tr5Item *i = &o->items[j];
                        if (i->object == 434)
                            i->hidden = 1;
                        if (i->object == TR5_GUNMAN) {
                            tr5_creature_release(o, i);
                            i->active = 0;
                            i->hidden = 1;
                            i->status = 3;
                        }
                    }
                clip_frame(d, w);
            }
        }
    } else {
        if (d->fade)
            d->fade = d->fade > 16 ? d->fade - 16 : 0;
        if (d->phase == 2) {
            if (!tr_cut_advance(&d->clip))
                d->phase = 3;
            else {
                clip_frame(d, w);
                if (d->clip.frame >= d->clip.frames - 8)
                    d->phase = 3;
            }
        }
    }
    if (d->locked && d->bars < 16)
        d->bars++;
    else if (!d->locked && d->bars)
        d->bars--;
}
