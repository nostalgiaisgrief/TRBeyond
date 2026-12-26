#ifndef TR5_LARA_H
#define TR5_LARA_H
#include "tr5_items.h"
#include "../player/tr5_player.h"
typedef struct Tr5Seam Tr5Seam;
typedef struct {
    GLuint meshes;
    Tr5Seam *joints[15];
    unsigned count[15], hair_count;
} Tr5Skin;
int tr5_skin_load(Tr5Skin *, const Tr5Scene *, Tr5Motion *, const char *);
void tr5_skin_free(Tr5Skin *);
void tr5_draw_lara(const Tr5Skin *, const Tr5Scene *, const Tr5Motion *, const Tr5Player *, const Tr5Hair *,
                   const Tr5ItemMeshes *);
void tr5_draw_skin_pose(const Tr5Skin *skin, const Tr5Scene *scene, const Tr5Motion *w, const Tr5Player *p,
                        const Tr5Hair *hair, const Tr5ItemMeshes *meshes, const Tr5Matrix pose[15], uint32_t mask);
#endif
