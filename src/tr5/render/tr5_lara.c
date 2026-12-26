#include "../player/tr5_combat.h"
#include "tr5_lara.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t bone, center;
    float p[3], uv[2], normal[3];
} Vertex;
struct Tr5Seam {
    uint32_t page, attr;
    Vertex vertices[3];
};

void tr5_skin_free(Tr5Skin *skin) {
    if (skin->meshes)
        glDeleteLists(skin->meshes, 21);
    for (int i = 1; i < 15; i++)
        free(skin->joints[i]);
    memset(skin, 0, sizeof *skin);
}

int tr5_skin_load(Tr5Skin *skin, const Tr5Scene *scene, Tr5Motion *motion, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    char magic[4];
    int ok = 0;
    if (fread(magic, 1, 4, f) != 4 || memcmp(magic, "LR52", 4))
        goto done;
    skin->meshes = glGenLists(21);
    if (!skin->meshes)
        goto done;
    for (unsigned i = 0; i < 15; i++)
        if (!tr5_compile_mesh(f, scene, skin->meshes + i))
            goto done;
    for (unsigned i = 1; i < 15; i++) {
        if (fread(skin->count + i, 4, 1, f) != 1 || skin->count[i] > 10000)
            goto done;
        unsigned n = skin->count[i];
        if (!n)
            continue;
        Tr5Seam *faces = skin->joints[i] = calloc(n, sizeof *faces);
        if (!faces || fread(faces, sizeof *faces, n, f) != n)
            goto done;
        for (unsigned j = 0; j < n; j++) {
            if (faces[j].page >= scene->page_count || faces[j].attr > 3)
                goto done;
            for (int k = 0; k < 3; k++)
                if (faces[j].vertices[k].bone >= 15)
                    goto done;
        }
    }
    if (fread(&skin->hair_count, 4, 1, f) != 1 || skin->hair_count > 6)
        goto done;
    if (skin->hair_count) {
        for (unsigned i = 0; i < skin->hair_count; i++)
            if (!tr5_compile_mesh(f, scene, skin->meshes + 15 + i))
                goto done;
        if (fread(motion->hair_bones, sizeof motion->hair_bones, 1, f) != 1 ||
            fread(motion->hair_spheres, sizeof motion->hair_spheres, 1, f) != 1)
            goto done;
    }
    ok = fgetc(f) == EOF && glGetError() == GL_NO_ERROR;
done:
    fclose(f);
    if (!ok)
        tr5_skin_free(skin);
    return ok;
}

/* 498596 bends the middle ring of knees and elbows. The outside vertices
   use the exact bone and bind position of the adjacent skin mesh. */
static void seam_vertex(const Tr5Motion *w, const Tr5Matrix *pose, int joint, const Vertex *v) {
    const float *m = pose[v->bone].m;
    float p[3], n[3], y = v->p[1], z = v->p[2], ny = v->normal[1], nz = v->normal[2];
    if (v->center && v->bone && (joint == 2 || joint == 5 || joint == 9 || joint == 12)) {
        int a[3], b[3];
        for (int i = 0; i < 3; i++) {
            a[i] = (int)(pose[v->bone - 1].m[4 + i] * 16384);
            b[i] = (int)(m[4 + i] * 16384);
        }
        int angle = tr5_joint_bend(w, joint, a, b);
        float s = tr5_sin(w, angle) / 16384.f, c = tr5_cos(w, angle) / 16384.f;
        float t = c * y - s * z;
        z = s * y + c * z;
        y = t;
        t = c * ny - s * nz;
        nz = s * ny + c * nz;
        ny = t;
    }
    for (int i = 0; i < 3; i++) {
        p[i] = m[i] * v->p[0] + m[i + 4] * y + m[i + 8] * z + m[i + 12];
        n[i] = m[i] * v->normal[0] + m[i + 4] * ny + m[i + 8] * nz;
    }
    glNormal3fv(n);
    glTexCoord2fv(v->uv);
    glVertex3fv(p);
}

void tr5_draw_lara(const Tr5Skin *skin, const Tr5Scene *scene, const Tr5Motion *w, const Tr5Player *p,
                   const Tr5Hair *hair, const Tr5ItemMeshes *meshes) {
    Tr5Matrix pose[15];
    if (!tr5_pose(w, p, pose))
        return;
    if (w->objects && p->gun_status)
        tr5_lara_joint_cache(w, p, &w->objects->lara_joints);
    tr5_draw_skin_pose(skin, scene, w, p, hair, meshes, pose, UINT32_MAX);
}
void tr5_draw_skin_pose(const Tr5Skin *skin, const Tr5Scene *scene, const Tr5Motion *w, const Tr5Player *p,
                        const Tr5Hair *hair, const Tr5ItemMeshes *meshes, const Tr5Matrix pose[15], uint32_t mask) {
    tr5_begin_models();
    glPushMatrix();
    tr5_position(p->x, p->y, p->z, p->yaw, p->pitch, p->roll);
    for (unsigned i = 0; i < 15; i++) {
        if (!(mask & (1u << i)))
            continue;
        glPushMatrix();
        glMultMatrixf(pose[i].m);
        int hand = i == 10 ? p->hand_objects[0] : i == 13 ? p->hand_objects[1] : 0;
        GLuint mesh = skin->meshes + i;
        if (i == 0 && mask == 0x81ff01ffu && meshes->model[407].count)
            mesh = meshes->model[407].first;
        if (hand > 0 && hand < TR5_OBJECT_COUNT && meshes->model[hand].count > i)
            mesh = meshes->model[hand].first + i;
        glCallList(mesh);
        if ((i == 1 || i == 4) && p->holster > 0 && p->holster < TR5_OBJECT_COUNT &&
            meshes->model[p->holster].count > 8)
            glCallList(meshes->model[p->holster].first + (i == 1 ? 4 : 8));
        glPopMatrix();
    }
    for (int i = 1; i < 15; i++)
        for (unsigned j = 0; (mask & (1u << i)) && j < skin->count[i]; j++) {
            const Tr5Seam *t = skin->joints[i] + j;
            tr5_bind_material(scene, t->page, t->attr);
            glBegin(GL_TRIANGLES);
            for (int k = 0; k < 3; k++)
                seam_vertex(w, pose, i, t->vertices + k);
            glEnd();
        }
    glPopMatrix();
    for (unsigned i = 0; i < skin->hair_count; i++) {
        const Tr5HairPoint *b = hair->point + i;
        glPushMatrix();
        tr5_position(b->x, b->y, b->z, b->yaw, b->pitch, 0);
        glCallList(skin->meshes + 15 + i);
        glPopMatrix();
    }
    glPopAttrib();
}
