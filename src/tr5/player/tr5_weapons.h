#ifndef TR5_WEAPONS_H
#define TR5_WEAPONS_H
#include "tr5_player.h"
void tr5_small_weapon_meshes(Tr5Player *, unsigned);
void tr5_small_weapon_draw(const Tr5Motion *, Tr5Player *);
void tr5_small_weapon_holster(const Tr5Motion *, Tr5Player *, unsigned);
void tr5_weapon_tick(Tr5Motion *, Tr5Player *, unsigned);
#endif
