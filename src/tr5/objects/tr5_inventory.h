#ifndef TR5_INVENTORY_H
#define TR5_INVENTORY_H
#include "tr5_objects.h"
int tr5_inventory_load(Tr5Motion *, const char *);
void tr5_inventory_carry(Tr5Motion *, Tr5Player *, const Tr5Motion *, const Tr5Player *);
void tr5_inventory_start(Tr5Motion *, Tr5Player *, int);
int tr5_inventory_add_equipment(Tr5Motion *, Tr5Player *, int, int);
int tr5_inventory_remove_equipment(Tr5Motion *, Tr5Player *, int, int *);
int tr5_inventory_puzzle_result(const Tr5Motion *, int);
int tr5_inventory_combine_puzzle(Tr5Motion *, int);
int tr5_inventory_add(Tr5Motion *, Tr5Player *, int);
int tr5_inventory_remove(Tr5Motion *, Tr5Player *, int, int *);
int tr5_inventory_use(Tr5Motion *, Tr5Player *, int);
int tr5_inventory_select_weapon(Tr5Player *, int);
int tr5_inventory_revolver_sight(Tr5Motion *, Tr5Player *, int);
#endif
