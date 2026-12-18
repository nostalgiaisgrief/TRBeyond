#ifndef TR2_TRANSPARENCY_H
#define TR2_TRANSPARENCY_H
#include "../data/tr2_level.h"
/* PS1 zero-colour texels are discarded even by opaque textured commands
   (0x34/0x3c). The level's blend attribute is not a colour-key enable bit.
   Imported PS1 pages preserve that distinction in their alpha channel;
   authored 0x8000 opaque black remains opaque. PC keeps its attribute rule. */
static inline int tr2_texture_cutout(const Tr2Level *level,const uint8_t *texture){
    return level->water_tint_authored || tr2_u16(texture)!=0;
}
/* PS1 attributes do not imply that a face actually contains transparent
   pixels. Fully solid faces must write depth rather than enter the PC keyed
   polygon sorter. Keep true cutouts and authored semi-transparency sorted. */
static inline int tr2_texture_sorted(const Tr2Level *level,const uint8_t *texture,int vertices){
    int attribute=tr2_u16(texture);
    if(attribute!=1 || !level->texture_cutout_bounds)return attribute!=0;
    return (level->texture_cutout_bounds[(texture-level->textures.data)/20] & (vertices==3?1:2))!=0;
}
/* Original PS1 authoring attributes, independent of installed level source. */
int tr2_transparent_face(const Tr2Level *level,unsigned texture,int mesh,int room,int vertices,int face,int coloured);
int tr2_transparent_sprite(const Tr2Level *level,unsigned sprite);
/* face < 0 tests whether a mesh contains authored reflection overlays. */
int tr2_reflective_face(const Tr2Level *level,unsigned mesh,int vertices,int face);
#endif
