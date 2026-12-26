#include "tr5_scene.h"
#include <stdlib.h>
#include <math.h>
#include <string.h>

typedef struct {
    uint32_t page, attr;
    float v[24];
} Triangle;
static int read_data(FILE *f, void *p, size_t n) { return fread(p, 1, n, f) == n; }

void tr5_bind_material(const Tr5Scene *scene, unsigned page, unsigned attr) {
    glBindTexture(GL_TEXTURE_2D, scene->pages[page]);
    if (attr) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, attr == 2 ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);
    } else
        glDisable(GL_BLEND);
}

GLuint tr5_texture(uint8_t *p, int w, int h, int bgra) {
    if (bgra)
        for (int i = 0; i < w * h * 4; i += 4) {
            uint8_t t = p[i];
            p[i] = p[i + 2];
            p[i + 2] = t;
        }
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, p);
    return id;
}
static int mesh_faces(const Tr5Scene *scene, FILE *f, unsigned n, int normals) {
    if (n > 1000000)
        return 0;
    for (unsigned i = 0; i < n; i++) {
        Triangle t;
        if (!read_data(f, &t, sizeof t) || t.page >= scene->page_count || t.attr > 3)
            return 0;
        for (int k = 0; k < 24; k++)
            if (!isfinite(t.v[k]))
                return 0;
        tr5_bind_material(scene, t.page, t.attr);
        glBegin(GL_TRIANGLES);
        for (int v = 0; v < 3; v++) {
            float *p = t.v + v * 8;
            if (normals)
                glNormal3fv(p + 5);
            else
                glColor3fv(p + 5);
            glTexCoord2fv(p + 3);
            glVertex3fv(p);
        }
        glEnd();
    }
    return 1;
}

int tr5_triangles(const Tr5Scene *scene, FILE *f, unsigned n) { return mesh_faces(scene, f, n, 0); }
int tr5_normal_faces(const Tr5Scene *scene, FILE *f, unsigned n) { return mesh_faces(scene, f, n, 1); }

int tr5_scene_load(Tr5Scene *scene, FILE *f) {
    char magic[4];
    unsigned rooms;
    int ok = 0;
    uint8_t *p = NULL;
    if (!read_data(f, magic, 4) || memcmp(magic, "T5S2", 4) || !read_data(f, &scene->page_count, 4) ||
        !read_data(f, &rooms, 4) || !scene->page_count || scene->page_count > 512 || !rooms || rooms > 4096)
        goto done;
    scene->pages = calloc(scene->page_count, sizeof *scene->pages);
    p = malloc(262144);
    if (!scene->pages || !p)
        goto done;
    for (unsigned i = 0; i < scene->page_count; i++) {
        if (!read_data(f, p, 262144))
            goto done;
        scene->pages[i] = tr5_texture(p, 256, 256, 1);
    }
    scene->first = glGenLists((GLsizei)rooms);
    if (!scene->first)
        goto done;
    scene->room_count = rooms;
    for (unsigned i = 0; i < rooms; i++) {
        unsigned n;
        if (!read_data(f, scene->alternate + i, 4) || scene->alternate[i] < -1 ||
            scene->alternate[i] >= (int)rooms || !read_data(f, &n, 4))
            goto done;
        if (scene->alternate[i] >= 0)
            scene->replacement[scene->alternate[i]] = 1;
        glNewList(scene->first + i, GL_COMPILE);
        int valid = tr5_triangles(scene, f, n);
        glEndList();
        if (!valid)
            goto done;
    }
    /* Older T5S2 caches have no separately drawn breakable meshes. */
    int tag = fgetc(f);
    if (tag != EOF) {
        unsigned count;
        if (tag != 'B' || !read_data(f, magic, 3) || memcmp(magic, "RK1", 3) || !read_data(f, &count, 4) ||
            !count || count > 65535)
            goto done;
        scene->breakables = calloc(count, sizeof *scene->breakables);
        if (!scene->breakables || !(scene->breakable_first = glGenLists((GLsizei)count)))
            goto done;
        scene->breakable_count = count;
        for (unsigned j = 0; j < count; j++) {
            struct Tr5Breakable *b = scene->breakables + j;
            unsigned faces;
            if (!read_data(f, &b->room, 4) || b->room >= rooms || !read_data(f, &b->instance, 4) ||
                !read_data(f, &faces, 4))
                goto done;
            glNewList(scene->breakable_first + j, GL_COMPILE);
            int valid = tr5_triangles(scene, f, faces);
            glEndList();
            if (!valid)
                goto done;
        }
    }
    ok = fgetc(f) == EOF;
done:
    free(p);
    if (!ok)
        tr5_scene_free(scene);
    return ok;
}

void tr5_scene_draw(const Tr5Scene *scene, int flipped) {
    for (unsigned i = 0; i < scene->room_count; i++) {
        if (scene->replacement[i])
            continue;
        int alternate = scene->alternate[i];
        unsigned room = (flipped || scene->flipped[i]) && alternate >= 0 ? (unsigned)alternate : i;
        glCallList(scene->first + room);
        for (unsigned j = 0; j < scene->breakable_count; j++)
            if (scene->breakables[j].room == room && !scene->breakables[j].hidden)
                glCallList(scene->breakable_first + j);
    }
}

void tr5_scene_free(Tr5Scene *scene) {
    if (scene->first)
        glDeleteLists(scene->first, (GLsizei)scene->room_count);
    if (scene->pages)
        glDeleteTextures((GLsizei)scene->page_count, scene->pages);
    if (scene->breakable_first)
        glDeleteLists(scene->breakable_first, (GLsizei)scene->breakable_count);
    free(scene->breakables);
    free(scene->pages);
    memset(scene, 0, sizeof *scene);
}

int tr5_compile_mesh(FILE *f, const Tr5Scene *scene, GLuint list) {
    unsigned count;
    if (fread(&count, 4, 1, f) != 1 || count > 100000)
        return 0;
    glNewList(list, GL_COMPILE);
    int ok = tr5_normal_faces(scene, f, count);
    glEndList();
    return ok;
}

void tr5_position(int x, int y, int z, int yaw, int pitch, int roll) {
    glTranslatef(x / 1024.f, -y / 1024.f, z / 1024.f);
    glScalef(1 / 1024.f, -1 / 1024.f, 1 / 1024.f);
    glRotatef(yaw * (360.f / 65536), 0, 1, 0);
    glRotatef(pitch * (360.f / 65536), 1, 0, 0);
    glRotatef(roll * (360.f / 65536), 0, 0, 1);
}

void tr5_begin_models(void) {
    glPushAttrib(GL_LIGHTING_BIT | GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);
    /* Preview lighting until room light selection is implemented. */
    const GLfloat ambient[] = {.5f, .5f, .5f, 1}, light[] = {-.4f, 1, -.5f, 0};
    glEnable(GL_NORMALIZE);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_POSITION, light);
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, (GLfloat[]){1, 1, 1, 1});
}
