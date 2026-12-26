#include "tr5_combat.h"
#include "tr5_player_internal.h"
#include <string.h>
#include <math.h>

int tr5_decode_rotation(const int16_t **words, const int16_t *end, int angles[3]) {
    const int16_t *p = *words;
    if (p >= end)
        return 0;
    uint16_t a = (uint16_t)*p++;
    angles[0] = angles[1] = angles[2] = 0;
    /* 0x42c310 shifts single-axis values by FOUR, leaving twelve angle bits. */
    if (a >> 14)
        angles[(a >> 14) - 1] = (a & 4095) << 4;
    else {
        if (p >= end)
            return 0;
        uint32_t packed = ((uint32_t)a << 16) | (uint16_t)*p++;
        angles[0] = (int)((packed >> 20) & 1023) << 6;
        angles[1] = (int)((packed >> 10) & 1023) << 6;
        angles[2] = (int)(packed & 1023) << 6;
    }
    *words = p;
    return 1;
}
typedef struct {
    int32_t m[12];
} FixedMatrix;
static FixedMatrix identity(void) {
    FixedMatrix m = {{16384, 0, 0, 0, 0, 16384, 0, 0, 0, 0, 16384, 0}};
    return m;
}
static void translate(FixedMatrix *m, int x, int y, int z) {
    for (int r = 0; r < 3; r++) {
        int32_t *p = m->m + r * 4;
        p[3] = (int32_t)((uint32_t)p[3] + (uint32_t)p[0] * (uint32_t)x + (uint32_t)p[1] * (uint32_t)y +
                         (uint32_t)p[2] * (uint32_t)z);
    }
}
static void rotate(const Tr5Motion *w, FixedMatrix *m, int angle, int axis) {
    if (!(uint16_t)angle)
        return;
    int s = tr5_sin(w, angle), c = tr5_cos(w, angle), i = (axis + 1) % 3, j = (axis + 2) % 3;
    for (int r = 0; r < 3; r++) {
        int32_t *p = m->m + 4 * r;
        uint32_t x = (uint32_t)p[i], y = (uint32_t)p[j];
        p[i] = (int32_t)(x * (uint32_t)c + y * (uint32_t)s) >> 14;
        p[j] = (int32_t)(y * (uint32_t)c - x * (uint32_t)s) >> 14;
    }
}
static int pose_words(const Tr5Motion *w, const int16_t *f, const int16_t *end, const int32_t *bones,
                      int count, Tr5Matrix *out, const Tr5Player *world_pose, const Tr5Player *look_pose,
                      Tr5JointCache *cache, const int16_t *aim) {
    const int16_t *p = f + 9;
    const int16_t *arm_rotation = NULL;
    int armed = look_pose && look_pose->weapon.type >= 1 && look_pose->weapon.type <= 3 &&
                look_pose->gun_status >= 2 && look_pose->gun_status <= 5;
    FixedMatrix m = identity(), stack[32];
    int depth = 0, axis_index = 0;
    if (world_pose) {
        rotate(w, &m, world_pose->yaw, 1);
        rotate(w, &m, world_pose->pitch, 0);
        rotate(w, &m, world_pose->roll, 2);
    }
    translate(&m, f[6], f[7], f[8]);
    for (int i = 0; i < count; i++) {
        if (i) {
            const int32_t *b = bones + (i - 1) * 4;
            if (b[0] & 1) {
                if (!depth)
                    return 0;
                m = stack[--depth];
            }
            if (b[0] & 2) {
                if (depth >= 32)
                    return 0;
                stack[depth++] = m;
            }
            translate(&m, b[1], b[2], b[3]);
        }
        int angles[3];
        if (!tr5_decode_rotation(&p, end, angles))
            return 0;
        /* Root 41eaa7: shoulder position follows the torso, while pistol/Uzi
           orientation starts from Lara's body rotation, then independent arm aim. */
        if (armed && i >= 8 && i <= 13) {
            if (i == 8 || i == 11) {
                const Tr5WeaponArm *arm = &look_pose->weapon.arms[i == 8 ? 1 : 0];
                if (arm->animation < 0 || (unsigned)arm->animation >= w->na)
                    return 0;
                const Tr5Animation *aa = &w->animations[arm->animation];
                int64_t at = (int64_t)aa->offset / 2 + (int64_t)(arm->frame - aa->base) * aa->size;
                if (at < 0 || at + aa->size > w->nf || aa->size < 10)
                    return 0;
                arm_rotation = w->frames + at + 9;
                for (int skip = 0; skip < i; skip++)
                    if (!tr5_decode_rotation(&arm_rotation, end, angles))
                        return 0;
                FixedMatrix basis = identity();
                if (world_pose) {
                    rotate(w, &basis, world_pose->yaw, 1);
                    rotate(w, &basis, world_pose->pitch, 0);
                    rotate(w, &basis, world_pose->roll, 2);
                }
                for (int r = 0; r < 3; r++)
                    for (int c = 0; c < 3; c++)
                        m.m[r * 4 + c] = basis.m[r * 4 + c];
                if (look_pose->weapon.type == 2) {
                    rotate(w, &m, look_pose->torso_yaw, 1);
                    rotate(w, &m, look_pose->torso_pitch, 0);
                } else {
                    rotate(w, &m, arm->yaw, 1);
                    rotate(w, &m, arm->pitch, 0);
                    rotate(w, &m, arm->roll, 2);
                }
            }
            if (!tr5_decode_rotation(&arm_rotation, end, angles))
                return 0;
        }
        rotate(w, &m, angles[1], 1);
        rotate(w, &m, angles[0], 0);
        rotate(w, &m, angles[2], 2);
        if (aim && i) {
            int flags = bones[4 * (i - 1)];
            const int axes[] = {1, 0, 2};
            for (int k = 0; k < 3; k++)
                if ((flags & (4 << axes[k])) && axis_index < 4)
                    rotate(w, &m, aim[axis_index++], axes[k]);
        }
        if (look_pose && (i == 7 || i == 14)) {
            rotate(w, &m, i == 7 ? look_pose->torso_yaw : look_pose->head_yaw, 1);
            rotate(w, &m, i == 7 ? look_pose->torso_pitch : look_pose->head_pitch, 0);
        }
        if (cache) {
            int joint = i == 14 ? 8 : i >= 8 ? i + 1 : i;
            memcpy(cache->joint[joint], m.m, sizeof m.m);
        }
        if (out) {
            memset(&out[i], 0, sizeof out[i]);
            for (int r = 0; r < 3; r++)
                for (int c = 0; c < 4; c++)
                    out[i].m[c * 4 + r] = m.m[r * 4 + c] / 16384.f;
            out[i].m[15] = 1;
        }
    }
    return 1;
}
/* Convert CUTSEQ's ten-bit triplets to the frame layout consumed
   by the normal Lara skeleton, including all joint seam transforms. */
int tr5_clip_pose(const Tr5Motion *w, const int16_t angles[45], Tr5Matrix out[15]) {
    int16_t f[39] = {0};
    for (int k = 0; k < 15; k++) {
        const int16_t *r = angles + 3 * k;
        unsigned word = ((r[0] & 1023u) << 20) | ((r[1] & 1023u) << 10) | (r[2] & 1023u);
        f[9 + 2 * k] = (int16_t)(word >> 16);
        f[10 + 2 * k] = (int16_t)word;
    }
    return pose_words(w, f, f + 39, &w->bones[0][0], 15, out, NULL, NULL, NULL, NULL);
}
static int pose_frame(const Tr5Motion *w, const Tr5Animation *a, unsigned offset, const int32_t *bones,
                      int count, Tr5Matrix *out, const Tr5Player *world_pose, const Tr5Player *look_pose,
                      Tr5JointCache *cache, const int16_t *aim) {
    if (offset + a->size > w->nf || a->size < 10)
        return 0;
    return pose_words(w, w->frames + offset, w->frames + w->nf, bones, count, out, world_pose, look_pose,
                      cache, aim);
}
/* Pose, hair, and camera bounds must use the same pair of keyframes. */
static const Tr5Animation *sample_frame(const Tr5Motion *w, const Tr5Player *p, unsigned *offset, int *rem,
                                        int *span) {
    if ((unsigned)p->animation >= w->na)
        return NULL;
    const Tr5Animation *a = &w->animations[p->animation];
    if (!a->rate || a->size < 10 || a->end < a->base)
        return NULL;
    int frame = clamp(p->frame, a->base, a->end) - a->base, index = frame / a->rate;
    *rem = frame % a->rate;
    *span = a->rate;
    if ((index + 1) * a->rate > a->end)
        *span = a->end - index * a->rate;
    *offset = a->offset / 2 + (unsigned)index * a->size;
    if (*offset > w->nf || w->nf - *offset < (unsigned)a->size * (*rem ? 2u : 1u))
        return NULL;
    return a;
}
int tr5_frame_bounds(const Tr5Motion *w, const Tr5Player *p, int bounds[6]) {
    unsigned offset;
    int rem, span;
    const Tr5Animation *a = sample_frame(w, p, &offset, &rem, &span);
    if (!a)
        return 0;
    const int16_t *b = w->frames + offset;
    for (int i = 0; i < 6; i++)
        bounds[i] = b[i] + (rem && span > 0 ? (b[a->size + i] - b[i]) * rem / span : 0);
    return 1;
}
static int sample_pose(const Tr5Motion *w, const Tr5Player *p, const int32_t *bones, int count,
                       Tr5Matrix *matrices, const Tr5Player *world, const int16_t *aim) {
    if (count < 1 || count > 32)
        return 0;
    unsigned offset;
    int rem, span;
    const Tr5Animation *a = sample_frame(w, p, &offset, &rem, &span);
    if (!a)
        return 0;
    const Tr5Player *look = bones == &w->bones[0][0] ? p : NULL;
    if (!pose_frame(w, a, offset, bones, count, matrices, world, look, NULL, aim))
        return 0;
    if (rem && span > 0) {
        Tr5Matrix next[32];
        if (!pose_frame(w, a, offset + a->size, bones, count, next, world, look, NULL, aim))
            return 0;
        float t = (float)rem / span;
        for (int i = 0; i < count; i++)
            for (int j = 0; j < 16; j++)
                matrices[i].m[j] += (next[i].m[j] - matrices[i].m[j]) * t;
    }
    return 1;
}
int tr5_model_pose(const Tr5Motion *w, const Tr5Player *p, const int32_t *bones, int count,
                   Tr5Matrix *matrices) {
    return sample_pose(w, p, bones, count, matrices, NULL, NULL);
}
int tr5_actor_pose(const Tr5Motion *w, const Tr5Item *item, Tr5Matrix *out, int world) {
    if ((unsigned)item->object >= 90 && item->object != 272 && item->object != 273)
        return 0;
    const Tr5Skeleton *s = &w->objects->skeletons[tr5_skeleton_slot(item->object)];
    return sample_pose(w, &item->pose, &s->bones[0][0], s->count, out, world ? &item->pose : NULL, item->aim)
               ? s->count
               : 0;
}
int tr5_actor_point(const Tr5Motion *w, const Tr5Item *item, int joint, int x, int y, int z, int out[3]) {
    Tr5Matrix m[32];
    if (joint < 0 || joint >= tr5_actor_pose(w, item, m, 1))
        return 0;
    const float *v = m[joint].m;
    int pos[] = {item->pose.x, item->pose.y, item->pose.z};
    for (int r = 0; r < 3; r++)
        out[r] = pos[r] + (int)floorf(v[r] * x + v[4 + r] * y + v[8 + r] * z + v[12 + r]);
    return 1;
}
int tr5_pose(const Tr5Motion *w, const Tr5Player *p, Tr5Matrix matrices[15]) {
    return tr5_model_pose(w, p, &w->bones[0][0], 15, matrices);
}
int tr5_head_point(const Tr5Motion *w, const Tr5Player *p, int xyz[3]) {
    unsigned offset;
    int rem, span;
    const Tr5Animation *a = sample_frame(w, p, &offset, &rem, &span);
    if (!a)
        return 0;
    Tr5Matrix m[15], n[15];
    if (!pose_frame(w, a, offset, &w->bones[0][0], 15, m, p, p, NULL, NULL))
        return 0;
    if (rem && !pose_frame(w, a, offset + a->size, &w->bones[0][0], 15, n, p, p, NULL, NULL))
        return 0;
    int result[3];
    for (int i = 0; i < 3; i++) {
        int total = 0;
        for (int j = 0; j < 4; j++) {
            int x = (int)(m[14].m[j * 4 + i] * 16384.f);
            if (rem) {
                int y = (int)(n[14].m[j * 4 + i] * 16384.f);
                if (span == 2 || (rem == 2 && span == 4))
                    x = (x + y) >> 1;
                else if (rem == 1)
                    x += (y - x) >> 2;
                else
                    x = y - ((y - x) >> 2);
            }
            total = (int)((uint32_t)total + (uint32_t)x * (uint32_t)(j < 3 ? xyz[j] : 1));
        }
        result[i] = total >> 14;
    }
    xyz[0] = result[0] + p->x;
    xyz[1] = result[1] + p->y;
    xyz[2] = result[2] + p->z;
    return 1;
}
int tr5_head(const Tr5Motion *w, const Tr5Player *p, int xyz[3]) {
    xyz[0] = xyz[1] = xyz[2] = 0;
    return tr5_head_point(w, p, xyz);
}

/* Dry adult-Lara HairControl, root 0x438c80. No secondary-motion library. */
static void hair_point(const Tr5Player *p, const Tr5Matrix *m, const int *local, int *out) {
    for (int r = 0; r < 3; r++) {
        float v = m->m[r] * local[0] + m->m[4 + r] * local[1] + m->m[8 + r] * local[2] + m->m[12 + r];
        out[r] = (int)floorf(v) + (r == 0 ? p->x : r == 1 ? p->y : p->z);
    }
}
static void hair_link(const Tr5Motion *w, const Tr5HairPoint *a, Tr5HairPoint *b, const int *bone) {
    FixedMatrix m = identity();
    rotate(w, &m, a->yaw, 1);
    rotate(w, &m, a->pitch, 0);
    translate(&m, bone[0], bone[1], bone[2]);
    b->x = a->x + (m.m[3] >> 14);
    b->y = a->y + (m.m[7] >> 14);
    b->z = a->z + (m.m[11] >> 14);
}
void tr5_hair_tick(Tr5Motion *w, const Tr5Player *p, Tr5Hair *h) {
    unsigned offset;
    int rem, span;
    const Tr5Animation *a = sample_frame(w, p, &offset, &rem, &span);
    if (!a)
        return;
    if (rem > (span >> 1))
        offset += a->size;
    Tr5Matrix pose[15];
    if (!pose_frame(w, a, offset, &w->bones[0][0], 15, pose, p, p, NULL, NULL))
        return;
    tr5_hair_pose_tick(w, p, h, pose);
}
void tr5_hair_pose_tick(Tr5Motion *w, const Tr5Player *p, Tr5Hair *h, const Tr5Matrix pose[15]) {
    const int joints[] = {0, 7, 14, 8, 11}, anchor[] = {-4, -4, -48};
    int spheres[5][4], root[3];
    for (int j = 0; j < 5; j++) {
        hair_point(p, &pose[joints[j]], w->hair_spheres[j], spheres[j]);
        spheres[j][3] = w->hair_spheres[j][3];
        if (j >= 3)
            spheres[j][3] = spheres[j][3] * 3 / 2;
    }
    hair_point(p, &pose[14], anchor, root);
    h->point[0].x = root[0];
    h->point[0].y = root[1];
    h->point[0].z = root[2];
    if (!h->initialized) {
        for (int j = 0; j < 6; j++)
            h->point[j].pitch = -16384;
        for (int j = 1; j < 7; j++)
            hair_link(w, &h->point[j - 1], &h->point[j], w->hair_bones[j - 1]);
        h->initialized = 1;
        return;
    }
    h->wind += (tr5_random_control(w) & 7) - 3;
    if (h->wind <= -2)
        h->wind++;
    else if (h->wind >= 9)
        h->wind--;
    h->wind_target = (h->wind_target + 2 * (tr5_random_control(w) & 63) - 64) & 0x1ffe;
    if (h->wind_target < 1024)
        h->wind_target = 2048 - h->wind_target;
    else if (h->wind_target > 3072)
        h->wind_target = 6144 - h->wind_target;
    h->wind_angle = (h->wind_angle + ((h->wind_target - h->wind_angle) >> 3)) & 0x1ffe;
    int wx = (w->trig[h->wind_angle] * h->wind) >> 12, wz = (w->trig[h->wind_angle + 1] * h->wind) >> 12,
        room = p->room;
    for (int j = 1; j < 7; j++) {
        Tr5HairPoint *b = &h->point[j], *prev = &h->point[j - 1];
        int ox = b->x, oy = b->y, oz = b->z;
        Tr5Query q = tr5_query(w, room, b->x, b->y, b->z);
        room = q.room;
        b->x += b->vx * 3 / 4;
        b->y += b->vy * 3 / 4;
        b->z += b->vz * 3 / 4;
        if (room >= 0 && (uint32_t)room < w->nr && (w->rooms[room].flags & 32)) {
            b->x += wx;
            b->z += wz;
        }
        b->y += 10;
        if (b->y > q.floor) {
            b->x = ox;
            b->z = oz;
        }
        for (int k = 0; k < 5; k++) {
            int dx = b->x - spheres[k][0], dy = b->y - spheres[k][1], dz = b->z - spheres[k][2],
                r = spheres[k][3], d2 = dx * dx + dy * dy + dz * dz;
            if (d2 < r * r) {
                int d = (int)sqrt((double)d2);
                if (!d)
                    d = 1;
                b->x = spheres[k][0] + dx * r / d;
                b->y = spheres[k][1] + dy * r / d;
                b->z = spheres[k][2] + dz * r / d;
            }
        }
        int dx = b->x - prev->x, dy = b->y - prev->y, dz = b->z - prev->z;
        prev->yaw = (int16_t)tr5_angle(w, dz, dx);
        prev->pitch = (int16_t)-tr5_angle(w, (int)sqrt((double)dx * dx + (double)dz * dz), dy);
        hair_link(w, prev, b, w->hair_bones[j == 6 ? 4 : j - 1]);
        b->vx = b->x - ox;
        b->vy = b->y - oy;
        b->vz = b->z - oz;
    }
}
int tr5_cached_joint(const Tr5JointCache *cache, const Tr5Player *player, int joint, int32_t xyz[3]) {
    if (joint < 0 || joint >= 15)
        return 0;
    const int32_t *m = cache->joint[joint];
    int32_t result[3], position[3] = {player->x, player->y, player->z};
    for (int r = 0; r < 3; r++) {
        uint32_t sum = (uint32_t)m[r * 4 + 3];
        for (int c = 0; c < 3; c++)
            sum += (uint32_t)m[r * 4 + c] * (uint32_t)xyz[c];
        result[r] = (int32_t)((uint32_t)((int32_t)sum >> 14) + (uint32_t)position[r]);
    }
    memcpy(xyz, result, sizeof result);
    return 1;
}
int tr5_lara_joint_cache(const Tr5Motion *w, const Tr5Player *p, Tr5JointCache *cache) {
    if (p->animation < 0 || (unsigned)p->animation >= w->na)
        return 0;
    const Tr5Animation *a = &w->animations[p->animation];
    if (!a->rate || p->frame < a->base || p->frame > a->end)
        return 0;
    int frame = p->frame - a->base, index = frame / a->rate, rem = frame % a->rate, span = a->rate;
    if ((index + 1) * span > a->end)
        span = a->end - index * a->rate;
    unsigned offset = a->offset / 2 + (unsigned)index * a->size;
    Tr5JointCache first, next;
    if (!pose_frame(w, a, offset, &w->bones[0][0], 15, NULL, p, p, &first, NULL))
        return 0;
    if (rem) {
        if (!pose_frame(w, a, offset + a->size, &w->bones[0][0], 15, NULL, p, p, &next, NULL))
            return 0;
        for (int i = 0; i < 15; i++)
            for (int j = 0; j < 12; j++) {
                int32_t x = first.joint[i][j], y = next.joint[i][j];
                if (span == 2 || (rem == 2 && span == 4))
                    x = (int32_t)((uint32_t)x + (uint32_t)y) >> 1;
                else if (rem == 1)
                    x = (int32_t)((uint32_t)x + (uint32_t)((int32_t)((uint32_t)y - (uint32_t)x) >> 2));
                else
                    x = (int32_t)((uint32_t)y - (uint32_t)((int32_t)((uint32_t)y - (uint32_t)x) >> 2));
                first.joint[i][j] = x;
            }
    }
    *cache = first;
    return 1;
}
/* TestCollision 479170: only the first overlapping sphere of the second item
   contributes its bit for each first-item sphere. Squared distances wrap as
   signed x86 dwords; equal surface distances do not count as contact. */
static int item_spheres(const Tr5Motion *w, const Tr5Item *item, int skip_centers, const int16_t *joints,
                        int joint_count, const int32_t *view, const int32_t *origin, Tr5ShotSphere *out,
                        int live_lara) {
    if (!item || item->object < 0 || item->object >= 90)
        return 0;
    const Tr5Skeleton *s = &w->objects->skeletons[item->object],
                      *meshes = live_lara && item->object == 0 ? &w->objects->skeletons[8] : s;
    const Tr5Player *p = &item->pose;
    if (!s->count || p->animation < 0 || (unsigned)p->animation >= w->na)
        return 0;
    const Tr5Animation *a = &w->animations[p->animation];
    if (!a->rate || a->size < 10)
        return 0;
    int frame = p->frame - a->base, index = frame / a->rate, rem = frame % a->rate, span = a->rate;
    if (frame < 0)
        return 0;
    if ((index + 1) * span > a->end)
        span = a->end - index * a->rate;
    if (rem > span / 2)
        index++;
    unsigned offset = a->offset / 2 + (unsigned)index * a->size;
    if (offset + a->size > w->nf)
        return 0;
    const int16_t *f = w->frames + offset, *words = f + 9, *end = w->frames + w->nf;
    FixedMatrix m = identity(), stack[32];
    int depth = 0, joint = 0;
    if (view) {
        memcpy(m.m, view, sizeof m.m);
        m.m[3] = m.m[7] = m.m[11] = 0;
        translate(&m, (int32_t)((uint32_t)p->x - (uint32_t)origin[0]),
                  (int32_t)((uint32_t)p->y - (uint32_t)origin[1]),
                  (int32_t)((uint32_t)p->z - (uint32_t)origin[2]));
    }
    rotate(w, &m, p->yaw, 1);
    rotate(w, &m, p->pitch, 0);
    rotate(w, &m, p->roll, 2);
    translate(&m, f[6], f[7], f[8]);
    for (int k = 0; k < s->count; k++) {
        int flags = 0;
        if (k) {
            const int32_t *b = s->bones[k - 1];
            flags = b[0];
            if (flags & 1) {
                if (!depth)
                    return 0;
                m = stack[--depth];
            }
            if (flags & 2) {
                if (depth >= 32)
                    return 0;
                stack[depth++] = m;
            }
            translate(&m, b[1], b[2], b[3]);
        }
        int angles[3];
        if (!tr5_decode_rotation(&words, end, angles))
            return 0;
        rotate(w, &m, angles[1], 1);
        rotate(w, &m, angles[0], 0);
        rotate(w, &m, angles[2], 2);
        if (!joints && item->object >= 33) {
            joints = item->aim;
            joint_count = 4;
        }
        if (joints) {
            const int bits[3] = {8, 4, 16}, axes[3] = {1, 0, 2};
            for (int n = 0; n < 3; n++)
                if (flags & bits[n]) {
                    if (joint >= joint_count)
                        return 0;
                    rotate(w, &m, joints[joint++], axes[n]);
                }
        }
        FixedMatrix center = m;
        if (!skip_centers)
            translate(&center, meshes->spheres[k][0], meshes->spheres[k][1], meshes->spheres[k][2]);
        out[k] = (Tr5ShotSphere){(int32_t)((uint32_t)(view ? 0 : p->x) + (uint32_t)(center.m[3] >> 14)),
                                 (int32_t)((uint32_t)(view ? 0 : p->y) + (uint32_t)(center.m[7] >> 14)),
                                 (int32_t)((uint32_t)(view ? 0 : p->z) + (uint32_t)(center.m[11] >> 14)),
                                 meshes->spheres[k][3]};
    }
    return s->count;
}
int tr5_item_spheres_view(const Tr5Motion *w, const Tr5Item *item, int skip_centers, const int16_t *joints,
                          int joint_count, const int32_t view[12], const int32_t origin[3],
                          Tr5ShotSphere *out) {
    if (!view || !origin)
        return 0;
    return item_spheres(w, item, skip_centers, joints, joint_count, view, origin, out, 0);
}
static uint32_t sphere_touch(const Tr5ShotSphere *a, int na, const Tr5ShotSphere *b, int nb,
                             uint32_t *other_mask) {
    uint32_t mask = 0, other = 0;
    for (int i = 0; i < na; i++)
        if (a[i].radius > 0)
            for (int j = 0; j < nb; j++)
                if (b[j].radius > 0) {
                    uint32_t dx = (uint32_t)b[j].x - (uint32_t)a[i].x,
                             dy = (uint32_t)b[j].y - (uint32_t)a[i].y,
                             dz = (uint32_t)b[j].z - (uint32_t)a[i].z;
                    uint32_t r = (uint32_t)a[i].radius + (uint32_t)b[j].radius;
                    if ((int32_t)(dx * dx + dy * dy + dz * dz) < (int32_t)(r * r)) {
                        mask |= 1u << i;
                        other |= 1u << j;
                        break;
                    }
                }
    if (other_mask)
        *other_mask = other;
    return mask;
}
uint32_t tr5_item_touch(const Tr5Motion *w, const Tr5Item *item, const Tr5Item *other, uint32_t *other_mask) {
    Tr5ShotSphere a[32], b[32];
    int na = item_spheres(w, item, 0, NULL, 0, NULL, NULL, a, 1),
        nb = item_spheres(w, other, 0, NULL, 0, NULL, NULL, b, 1);
    return sphere_touch(a, na, b, nb, other_mask);
}
