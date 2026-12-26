#include "tr5_inventory_view.h"
#include "../objects/tr5_inventory.h"
#include "../../shared/ui/inventory_carousel.h"
#include "../../shared/ui/menu_actions.h"
#include <math.h>
#include <string.h>

enum { UNLIMITED = 100, USE, COMBINE, SEPARATE, EQUIP };
static int ammo_index(int id) {
    switch (id) {
    case 337:
        return 3;
    case 339:
        return 4;
    case 340:
        return 7;
    case 342:
        return 6;
    case 343:
        return 8;
    case 346:
        return 5;
    case 348:
        return 2;
    default:
        return 0;
    }
}
static int quantity(const Tr5Motion *w, const Tr5Player *p, int id) {
    int ammo = ammo_index(id);
    return ammo ? p->weapon.ammo[ammo] : w->objects->inventory[id];
}
static int small_weapon(int id) { return id == 334 || id == 336 || id == 347; }
static int extra_option(const Tr5Motion *w, const Tr5Player *p, int id) {
    if (tr5_inventory_puzzle_result(w, id))
        return COMBINE;
    if (id != 347)
        return 0;
    if (p->weapon.owned[2] & 4)
        return SEPARATE;
    return w->objects->inventory[351] ? COMBINE : 0;
}
void tr5_inventory_open(Tr5InventoryView *v, const Tr5Motion *w, Tr5Player *p) {
    const Tr5Objects *o = w->objects;
    memset(v, 0, sizeof *v);
    int listed[TR5_OBJECT_COUNT] = {0};
    for (int slot = 0; slot < 100; slot++) {
        int id = o->script.definitions[slot].object;
        if (listed[id] || !quantity(w, p, id) || id == 223 || id == 249)
            continue;
        if ((id == 347 && slot == 3 && (p->weapon.owned[2] & 4)) ||
            (id == 345 && slot == 7 && (p->weapon.owned[5] & 2)))
            continue;
        if (id == 346 && slot != 14)
            continue;
        if (p->inventory_request == id)
            v->index = v->count;
        listed[id] = 1;
        v->slots[v->count++] = slot;
        v->brightness[slot] = 32;
    }
    p->inventory_request = -1;
    v->active = v->count > 0;
}
static int action_for(int id) {
    if (small_weapon(id) || id == 338 || id == 341 || id == 345)
        return EQUIP;
    if (id == 240 || id == 349 || id == 350 || (id >= 172 && id < 180) || (id >= 196 && id < 204))
        return USE;
    return 0;
}
static int action_available(const Tr5Player *p, int id) {
    if (action_for(id) == EQUIP)
        return small_weapon(id) && p->weapon.type <= 3;
    return action_for(id) == USE;
}
void tr5_inventory_input(Tr5InventoryView *v, Tr5Motion *w, Tr5Player *p, unsigned input) {
    if (!v->active)
        return;
    if (input & TOMB_RING_BACK) {
        v->active = 0;
        return;
    }
    if (v->motion)
        return;
    int id = w->objects->script.definitions[v->slots[v->index]].object;
    int extra = extra_option(w, p, id);
    if (v->count > 1 && (input & (TOMB_RING_LEFT | TOMB_RING_RIGHT))) {
        v->motion = input & TOMB_RING_LEFT ? 8192 : -8192;
        v->option = 0;
    } else if (extra && action_for(id) && (input & (TOMB_MENU_UP | TOMB_MENU_DOWN)))
        v->option = !v->option;
    else if (input & TOMB_RING_SELECT) {
        if (extra == COMBINE && id != 347) {
            int result = tr5_inventory_combine_puzzle(w, id);
            if (result) {
                p->inventory_request = result;
                tr5_inventory_open(v, w, p);
            }
        } else if (v->option && extra) {
            if (tr5_inventory_revolver_sight(w, p, extra == SEPARATE)) {
                p->inventory_request = id;
                tr5_inventory_open(v, w, p);
            }
        } else if (action_available(p, id) && tr5_inventory_use(w, p, id))
            v->active = 0;
    }
}
void tr5_inventory_tick(Tr5InventoryView *v, const Tr5Motion *w) {
    if (!v->active)
        return;
    v->ticks++;
    int selected = (v->index + v->count + (v->motion < 0 ? 1 : v->motion > 0 ? -1 : 0)) % v->count;
    for (int i = 0; i < v->count; i++) {
        int slot = v->slots[i];
        if (i == v->index && !v->motion && (w->objects->script.definitions[slot].flags & 2))
            v->angle[slot] += 1022;
        else
            v->angle[slot] = tomb_inventory_rest_angle(v->angle[slot]);
        int target = i == selected ? 160 : 32;
        if (v->brightness[slot] < target)
            v->brightness[slot] += 16;
        else if (v->brightness[slot] > target)
            v->brightness[slot] -= 16;
    }
    if (v->motion) {
        v->motion += v->motion < 0 ? -8192 : 8192;
        if (v->motion >= 65536 || v->motion <= -65536) {
            v->index = selected;
            v->motion = 0;
        }
    }
}
static void model(const Tr5Motion *w, const Tr5ItemMeshes *meshes, const Tr5InventoryDefinition *d, float x,
                  int brightness, int angle) {
    const Tr5ItemModel *m = meshes->model + d->object;
    int a = w->objects->object_animations[d->object];
    if (!m->count || (unsigned)a >= w->na || d->z <= 0)
        return;
    Tr5Player item = {0};
    Tr5Matrix pose[32];
    item.animation = (int16_t)a;
    item.frame = w->animations[a].base;
    if (!tr5_model_pose(w, &item, m->bones, m->count, pose))
        return;
    double y = 84 + d->y, unit = 16 * tan(0x38e0 * 3.141592653589793 / 65536.) / 320;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-x * unit, (640 - x) * unit, (y - 480) * unit, y * unit, 16, 20000);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glScalef(1, -1, -1);
    glTranslatef(0, 0, d->z);
    glRotatef((d->yaw + angle) * (360.f / 65536), 0, 1, 0);
    glRotatef(d->pitch * (360.f / 65536), 1, 0, 0);
    glRotatef(d->roll * (360.f / 65536), 0, 0, 1);
    float scale = brightness / 127.f;
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, (GLfloat[]){scale, scale, scale, 1});
    for (unsigned j = 0; j < m->count; j++)
        if (d->mask & (1u << j)) {
            glPushMatrix();
            glMultMatrixf(pose[j].m);
            glCallList(m->first + j);
            glPopMatrix();
        }
}
static void flat(void) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 640, 480, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_LIGHTING);
}
void tr5_inventory_draw(const Tr5InventoryView *v, const Tr5Font *font, const Tr5Motion *w,
                        const Tr5Player *p, const Tr5ItemMeshes *meshes, int width, int height) {
    const Tr5InventoryScript *script = &w->objects->script;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    flat();
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0, 0, .72f);
    glRectf(0, 0, 640, 480);
    float scale = fminf(width / 640.f, height / 480.f);
    glViewport((int)((width - 640 * scale) / 2), (int)((height - 480 * scale) / 2), (int)(640 * scale),
               (int)(480 * scale));
    glClear(GL_DEPTH_BUFFER_BIT);
    tr5_begin_models();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, .01f);
    TombInventoryCell cells[8];
    int count = tomb_inventory_layout(v->count, v->index, v->motion, cells);
    for (int i = 0; i < count; i++) {
        if (!cells[i].alpha)
            continue;
        int slot = v->slots[cells[i].index];
        model(w, meshes, script->definitions + slot, (float)cells[i].x,
              v->brightness[slot] * cells[i].alpha / 128, v->angle[slot]);
    }
    glPopAttrib();
    flat();
    if (!v->motion) {
        int slot = v->slots[v->index], id = script->definitions[slot].object;
        int qty = quantity(w, p, id), act = action_for(id), extra = extra_option(w, p, id);
        char label[128];
        const char *name = script->labels[slot];
        if (qty == -1) {
            const char *pattern = script->labels[UNLIMITED], *mark = strstr(pattern, "%s");
            if (mark)
                snprintf(label, sizeof label, "%.*s%s%s", (int)(mark - pattern), pattern, name, mark + 2);
            else
                snprintf(label, sizeof label, "%s", name);
        } else if (qty > 1 || ammo_index(id) || id == 349 || id == 350 || id == 355)
            snprintf(label, sizeof label, "%d x %s", qty, name);
        else
            snprintf(label, sizeof label, "%s", name);
        tr5_text_draw(font, v->ticks, 320, 150, label, 0, 1);
        if (act)
            tr5_text_draw(font, v->ticks, 320, 206, script->labels[act], !v->option, action_available(p, id));
        if (extra)
            tr5_text_draw(font, v->ticks, 320, act ? 232 : 206, script->labels[extra], !act || v->option, 1);
    }
    glPopAttrib();
}
