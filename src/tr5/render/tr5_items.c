#include <stdlib.h>
#include "tr5_items.h"
#include "../ai/tr5_creature.h"
#include "../player/tr5_combat.h"
#include <math.h>
#include <string.h>

void tr5_items_free(Tr5ItemMeshes *meshes) {
    for (unsigned j = 0; j < TR5_OBJECT_COUNT; j++) {
        Tr5ItemModel *m = meshes->model + j;
        free(m->bones);
        if (m->first)
            glDeleteLists(m->first, m->count);
    }
    memset(meshes, 0, sizeof *meshes);
}
static int load_model(Tr5ItemMeshes *meshes, const Tr5World *w, const Tr5Scene *scene, FILE *f) {
    unsigned id, count;
    if (!fread(&id, 4, 1, f) || id >= TR5_OBJECT_COUNT || !fread(&count, 4, 1, f) || !count || count > 32)
        return 0;
    Tr5ItemModel *m = meshes->model + id;
    if (m->first)
        return 0;
    for (unsigned j = 0; j < w->models.count; j++) {
        const uint8_t *src = w->models.data + 20 * j;
        uint32_t obj, bone;
        uint16_t parts;
        memcpy(&obj, src, 4);
        if (obj != id)
            continue;
        memcpy(&parts, src + 4, 2);
        memcpy(&bone, src + 8, 4);
        if (parts != count)
            return 0;
        if (count > 1) {
            if (bone > w->bones.count || w->bones.count - bone < 4 * (count - 1))
                return 0;
            size_t size = 16 * (count - 1);
            m->bones = malloc(size);
            if (!m->bones)
                return 0;
            memcpy(m->bones, w->bones.data + 4 * bone, size);
        }
        m->first = glGenLists(count);
        m->count = count;
        if (!m->first)
            return 0;
        for (unsigned k = 0; k < count; k++)
            if (!tr5_compile_mesh(f, scene, m->first + k))
                return 0;
        return 1;
    }
    return 0;
}
int tr5_items_load(Tr5ItemMeshes *meshes, const Tr5World *w, const Tr5Scene *scene, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    char magic[4];
    unsigned n = 0;
    int ok =
        fread(magic, 4, 1, f) && !memcmp(magic, "T5M1", 4) && fread(&n, 4, 1, f) && n <= TR5_OBJECT_COUNT;
    for (unsigned i = 0; ok && i < n; i++)
        ok = load_model(meshes, w, scene, f);
    ok = ok && fgetc(f) == EOF;
    fclose(f);
    return ok;
}
/* Soft additive highlights. Keep drawing independent of control RNG. */
static void glow(const float view[16], int x, int y, int z, float radius, int kind) {
    float cx = x / 1024.f, cy = -y / 1024.f, cz = z / 1024.f;
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1, 1, .8f, 1);
    glVertex3f(cx, cy, cz);
    glColor4f(kind == 1 ? .2f : 1.f, kind == 1 ? .8f : .35f, kind == 1 ? 1.f : .05f, 0);
    for (int n = 0; n <= 12; n++) {
        float a = n * 0.52359878f, u = radius * cosf(a) / 1024.f, v = radius * sinf(a) / 1024.f;
        glVertex3f(cx + view[0] * u + view[1] * v, cy + view[4] * u + view[5] * v,
                   cz + view[8] * u + view[9] * v);
    }
    glEnd();
}
static void effects(const Tr5ItemMeshes *meshes, const Tr5Motion *w) {
    const Tr5Objects *o = w->objects;
    const Tr5ItemModel *projectile = meshes->model + 367;
    float view[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, view);
    for (int n = 0; n < TR5_MAX_MISSILES; n++) {
        const Tr5Missile *m = o->missiles + n;
        const Tr5ItemModel *model = m->type >= 144 ? meshes->model + m->type : projectile;
        unsigned mesh = m->type >= 144 ? 0 : 8;
        if (!m->active || model->count <= mesh)
            continue;
        glPushMatrix();
        tr5_position(m->x, m->y, m->z, m->yaw, m->pitch, m->roll);
        glCallList(model->first + mesh);
        glPopMatrix();
    }
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glDisable(GL_ALPHA_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    for (int n = 0; n < TR5_MAX_MISSILES; n++) {
        const Tr5Missile *m = o->missiles + n;
        if (m->active && m->type < 144)
            glow(view, m->x, m->y, m->z, 192, m->type);
    }
    const Tr5MechanicalHead *h = &o->head;
    if (h->owner && h->phase == 2 && h->timer > 0) {
        for (int k = 0; k < 2; k++) {
            if (!(h->owner->mesh_bits & (2u << k)))
                continue;
            const int *a = h->eye[k], *b = h->end[k];
            glow(view, a[0], a[1], a[2], h->timer, 1);
            if (h->timer < 90)
                continue;
            glBegin(GL_QUAD_STRIP);
            for (int n = 0; n <= 32; n++) {
                float t = n / 32.f;
                float x = (a[0] + (b[0] - a[0]) * t) / 1024.f, y = -(a[1] + (b[1] - a[1]) * t) / 1024.f,
                      z = (a[2] + (b[2] - a[2]) * t) / 1024.f;
                glColor4f(.32f, 1.f, .55f, h->life < 16 ? h->life / 16.f : 1.f);
                for (int side = -1; side <= 1; side += 2)
                    glVertex3f(x + view[1] * side * .009f, y + view[5] * side * .009f,
                               z + view[9] * side * .009f);
            }
            glEnd();
        }
    }
    for (int n = 0; n < 16; n++) {
        const Tr5Wave *a = o->waves + n;
        if (!a->ticks)
            continue;
        glBegin(GL_QUAD_STRIP);
        for (int k = 0; k <= 32; k++) {
            float t = k * .19634954f;
            for (int side = 0; side <= 1; side++) {
                float r = side ? a->outer : a->inner;
                glColor4ub(a->colour & 255, (a->colour >> 8) & 255, (a->colour >> 16) & 255,
                           side ? 0 : (a->ticks < 8 ? a->ticks * 28 : 224));
                glVertex3f((a->x + r * cosf(t)) / 1024.f, -a->y / 1024.f, (a->z + r * sinf(t)) / 1024.f);
            }
        }
        glEnd();
    }
    for (int n = 0; n < TR5_MAX_IMPACTS; n++) {
        const Tr5Impact *e = o->impacts + n;
        if (e->ticks)
            glow(view, e->x, e->y, e->z, 36.f * e->ticks, e->kind);
    }
    for (unsigned n = 0; n < o->nitems; n++) {
        const Tr5Item *i = o->items + n;
        if (!i->active || i->hidden || !i->fired)
            continue;
        int pos[3];
        if (i->object == TR5_ARMED_CREW ? tr5_actor_point(w, i, 13, -50, 220, 60, pos)
                                        : tr5_actor_point(w, i, 14, -55, 200, 5, pos))
            glow(view, pos[0], pos[1], pos[2], 64.f * i->fired, 0);
        if (i->object == TR5_DUAL_GUNMAN && tr5_actor_point(w, i, 11, 60, 200, 0, pos))
            glow(view, pos[0], pos[1], pos[2], 64.f * i->fired, 0);
    }
    glPopAttrib();
}
void tr5_draw_items(const Tr5ItemMeshes *meshes, const Tr5Motion *w) {
    tr5_begin_models();
    for (unsigned j = 0; j < w->objects->nitems; j++) {
        const Tr5Item *i = w->objects->items + j;
        const Tr5Player *p = &i->pose;
        int trap = i->object == 105 || i->object == 106 || i->object == 109 || i->object == 117;
        if (i->hidden || w->objects->pickup_owner[j] >= 0 ||
            (i->object < 118 && !trap && i != w->objects->head.owner &&
             (!i->combat_flags || i->status == 3 || (!i->active && i->status != 2))) ||
            /* 47600c clears the flame emitter draw callback. */
            i->object == 122 || i->object == 156 || i->object >= 448)
            continue;
        if (i->object == 117 && (i->status == 3 || i->trap_age <= 0))
            continue;
        if (i->object == 134 && (i->trigger < 0 || !i->block_progress))
            continue;
        const Tr5ItemModel *m = meshes->model + i->object;
        Tr5Matrix pose[32];
        if (!m->count)
            continue;
        if ((tr5_rome_actor(i->object) || i->object == TR5_CHEF || tr5_guard_actor(i->object) ||
             i->object == TR5_SUBMARINE || i->object == TR5_SNIPER || i->object == TR5_HOUND)
                ? tr5_actor_pose(w, i, pose, 0) != (int)m->count
                : !tr5_model_pose(w, p, m->bones, m->count, pose))
            continue;
        glPushMatrix();
        tr5_position(p->x, p->y, p->z, p->yaw, p->pitch, p->roll);
        if (i->object == 117)
            glScalef(1, i->trap_age / 4096.f, 1);
        if (i->object == 134)
            glScalef(1, i->block_progress / 4096.f, 1);
        /* Existing imports may lack the alternate model. Keep the base pose in either case. */
        if (i->swap_mesh && i->object == 164 && meshes->model[165].count == m->count)
            m = &meshes->model[165];
        for (unsigned k = 0; k < m->count; k++) {
            if (!(i->mesh_bits & (1u << k)))
                continue;
            glPushMatrix();
            glMultMatrixf(pose[k].m);
            /* PC 4746f5 supplies alternate hands and holster for object 51. */
            const Tr5ItemModel *part = m;
            if (i->object == TR5_ARMED_CREW && (i->swap_mesh & (1u << k)) &&
                meshes->model[406].count == m->count)
                part = &meshes->model[406];
            glCallList(part->first + k);
            glPopMatrix();
        }
        glPopMatrix();
    }
    effects(meshes, w);
    glPopAttrib();
}
