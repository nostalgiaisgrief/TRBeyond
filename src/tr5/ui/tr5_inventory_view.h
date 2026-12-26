#ifndef TR5_INVENTORY_VIEW_H
#define TR5_INVENTORY_VIEW_H
#include "tr5_font.h"
#include "../render/tr5_items.h"
typedef struct {
    int active, count, index, motion, option;
    int slots[100], brightness[100];
    uint16_t angle[100];
    unsigned ticks;
} Tr5InventoryView;
void tr5_inventory_open(Tr5InventoryView *, const Tr5Motion *, Tr5Player *);
void tr5_inventory_input(Tr5InventoryView *, Tr5Motion *, Tr5Player *, unsigned);
void tr5_inventory_tick(Tr5InventoryView *, const Tr5Motion *);
void tr5_inventory_draw(const Tr5InventoryView *, const Tr5Font *, const Tr5Motion *, const Tr5Player *,
                        const Tr5ItemMeshes *, int, int);
#endif
