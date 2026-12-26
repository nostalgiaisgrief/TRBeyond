#include "tr5_cinematic.h"
/* 421e90. Actor translations have a different scale from the camera.
   Hierarchy and the meshes come from the current level's models. */
void tr5_draw_clip(const Tr5Director *d, const Tr5ItemMeshes *meshes) {
    const TrCutClip *c = &d->clip;
    tr5_begin_models();
    for (int j = 0; j < c->actor_count; j++) {
        const TrCutTrack *t = c->actors + j;
        int id = t->object;
        if (!id)
            continue;
        if ((unsigned)id >= TR5_OBJECT_COUNT || !d->masks[j])
            continue;
        const Tr5ItemModel *model = meshes->model + id;
        if (!model->count || model->count + 1 != (unsigned)t->count)
            continue;
        glPushMatrix();
        tr5_position(c->origin[0], c->origin[1], c->origin[2], c->id == 2 ? -32768 : 0, 0, 0);
        const int16_t *v = t->nodes[0].value;
        glTranslatef(3 * v[0], 3 * v[1], 3 * v[2]);
        int depth = 0;
        for (unsigned k = 0; k < model->count; k++) {
            if (k) {
                const int32_t *b = model->bones + 4 * (k - 1);
                if ((b[0] & 1) && depth) {
                    glPopMatrix();
                    depth--;
                }
                if (b[0] & 2) {
                    glPushMatrix();
                    depth++;
                }
                glTranslatef(b[1], b[2], b[3]);
            }
            const int16_t *r = t->nodes[k + 1].value;
            glRotatef(r[1] * (360.f / 1024), 0, 1, 0);
            glRotatef(r[0] * (360.f / 1024), 1, 0, 0);
            glRotatef(r[2] * (360.f / 1024), 0, 0, 1);
            if (d->masks[j] & (1u << k))
                glCallList(model->first + k);
        }
        while (depth-- > 0)
            glPopMatrix();
        glPopMatrix();
    }
    glPopAttrib();
}
void tr5_draw_borders(const Tr5Director *d) {
    if (!d->bars && !d->fade)
        return;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    float h = d->bars / 128.f;
    glColor4f(0, 0, 0, 1);
    glRectf(-1, -1, 1, -1 + h);
    glRectf(-1, 1 - h, 1, 1);
    glColor4f(0, 0, 0, d->fade / 255.f);
    glRectf(-1, -1, 1, 1);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
}
