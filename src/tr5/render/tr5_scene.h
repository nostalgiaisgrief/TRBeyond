#ifndef TR5_SCENE_H
#define TR5_SCENE_H
#include <windows.h>
#include <GL/gl.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    GLuint first, *pages, breakable_first;
    struct Tr5Breakable {
        unsigned room, instance;
        int hidden;
    } *breakables;
    unsigned breakable_count;
    unsigned page_count, room_count;
    int32_t alternate[4096];
    uint8_t replacement[4096], flipped[4096];
} Tr5Scene;

void tr5_bind_material(const Tr5Scene *scene, unsigned page, unsigned attr);
GLuint tr5_texture(uint8_t *pixels, int width, int height, int bgra);
int tr5_triangles(const Tr5Scene *scene, FILE *file, unsigned count);
int tr5_normal_faces(const Tr5Scene *scene, FILE *file, unsigned count);
int tr5_scene_load(Tr5Scene *scene, FILE *file);
void tr5_scene_draw(const Tr5Scene *scene, int flipped);
void tr5_scene_free(Tr5Scene *scene);
int tr5_compile_mesh(FILE *, const Tr5Scene *, GLuint);
void tr5_position(int, int, int, int, int, int);
void tr5_begin_models(void);
#endif
