#ifndef TR5_ITEMS_H
#define TR5_ITEMS_H
#include "tr5_scene.h"
#include "../objects/tr5_objects.h"
typedef struct {
    GLuint first;
    unsigned count;
    int32_t *bones;
} Tr5ItemModel;
typedef struct {
    Tr5ItemModel model[TR5_OBJECT_COUNT];
} Tr5ItemMeshes;
int tr5_items_load(Tr5ItemMeshes *, const Tr5World *, const Tr5Scene *, const char *);
void tr5_items_free(Tr5ItemMeshes *);
void tr5_draw_items(const Tr5ItemMeshes *, const Tr5Motion *);
#endif
