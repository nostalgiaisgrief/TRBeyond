#include "tr5_inventory.h"
#include "../ai/tr5_creature.h"
#include "../player/tr5_weapons.h"
#include <stdio.h>
#include <string.h>
_Static_assert(sizeof(Tr5InventoryDefinition) == 20 && sizeof(Tr5InventoryScript) == 8976,
               "TR5 PC script cache");
int tr5_inventory_load(Tr5Motion *w, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    char magic[4];
    Tr5InventoryScript *script = &w->objects->script;
    int ok = fread(magic, 4, 1, f) && !memcmp(magic, "T5V1", 4) && fread(script, sizeof *script, 1, f) &&
             fgetc(f) == EOF;
    fclose(f);
    if (!ok || script->num_grants > 100 || script->num_removals > 100)
        return 0;
    for (unsigned i = 1; i < 4; i++)
        if ((unsigned)script->gun_frames[i][0] >= TR5_OBJECT_COUNT)
            return 0;
    for (unsigned i = 0; i < 100; i++) {
        int id = script->definitions[i].object;
        if (script->grants[i] >= 100 || script->removals[i] >= 100 || id < 0 || id >= TR5_OBJECT_COUNT)
            return 0;
    }
    for (unsigned i = 0; i < 105; i++)
        if (!memchr(script->labels[i], 0, 64))
            return 0;
    return 1;
}
/* AddPickup 463b60 equipment branches. Ammo slots 7/8 are alternate shotgun/
   crossbow ammo. Ownership retains the original selection/accessory bits. */
int tr5_inventory_add_equipment(Tr5Motion *w, Tr5Player *p, int object, int file_id) {
    struct Tr5Equipment *g = &p->weapon;
    int type = 0, ammo = 0, amount = 0;
    switch (object) {
    case 334:
        type = 1;
        break;
    case 336:
        type = 3;
        ammo = 3;
        amount = 30;
        break;
    case 338:
        type = 4;
        ammo = 4;
        amount = 36;
        break;
    case 347:
        type = 2;
        ammo = 2;
        amount = 6;
        break;
    case 341:
        type = 6;
        if (file_id >= 11 && file_id <= 14) {
            g->owned[6] = 13;
            g->ammo[8] = 0;
            w->objects->inventory[341] = 1;
            return 1;
        }
        ammo = 6;
        amount = 10;
        break;
    case 345:
        type = 5;
        ammo = 5;
        amount = file_id == 12 ? 0 : 30;
        g->clear_cutscene_flags |= 1u << 23;
        break;
    case 337:
        ammo = 3;
        amount = 30;
        break;
    case 339:
        ammo = 4;
        amount = 36;
        break;
    case 340:
        ammo = 7;
        amount = 36;
        break;
    case 342:
        ammo = 6;
        amount = 1;
        break;
    case 343:
        ammo = 8;
        amount = 10;
        break;
    case 346:
        ammo = 5;
        amount = 30;
        break;
    case 348:
        ammo = 2;
        amount = 6;
        break;
    case 349:
    case 350:
    case 355:
        if (w->objects->inventory[object] != -1)
            w->objects->inventory[object] =
                (int16_t)(w->objects->inventory[object] + (object == 355 ? 12 : 1));
        return 1;
    case 351:
    case 353: {
        int flags = 0;
        for (int k = 1; k <= 6; k++)
            flags |= g->owned[k];
        if (!(flags & (object == 351 ? 4 : 2)))
            w->objects->inventory[object] = 1;
        return 1;
    }
    case 352:
        w->objects->inventory[object] = 1;
        return 1;
    default:
        return 0;
    }
    if (type) {
        if (!(g->owned[type] & 1))
            g->owned[type] = 9;
        w->objects->inventory[object] = 1;
    }
    if (type == 1) {
        g->ammo[1] = -1;
        g->owns_pistols = 1;
    }
    if (ammo && g->ammo[ammo] != -1)
        g->ammo[ammo] = (int16_t)(g->ammo[ammo] + amount);
    return 1;
}
/* Script removal 4640b0. Removing pistols resets the selected weapon even
   when a different weapon was selected; alternate ammunition is preserved. */
int tr5_inventory_remove_equipment(Tr5Motion *w, Tr5Player *p, int object, int *holster) {
    struct Tr5Equipment *g = &p->weapon;
    int type = 0;
    switch ((int16_t)object) {
    case 334:
        g->owned[1] = 0;
        g->owns_pistols = 0;
        p->gun_status = 0;
        g->last = g->type = g->requested = 0;
        if (holster)
            *holster = 13;
        w->objects->inventory[334] = 0;
        return 1;
    case 336:
        type = 3;
        break;
    case 338:
        type = 4;
        break;
    case 347:
        type = 2;
        break;
    case 341:
        type = 6;
        break;
    case 345:
        type = 5;
        break;
    case 349:
    case 350:
    case 351:
    case 352:
    case 353:
    case 355:
        w->objects->inventory[(int16_t)object] = 0;
        return 1;
    default:
        return 0;
    }
    g->owned[type] = 0;
    g->ammo[type] = 0;
    w->objects->inventory[(int16_t)object] = 0;
    return 1;
}
/* Remaining AddPickup 463dfd..463f93 / RemovePickup 4641a1..4642c8.
   Inventory cells represent the original individual bits and signed bytes. */
/* PC combination table 509728, slots 43 + 44 -> 32. */
/* PC 463290 / 4632c0 consume a specific pair, even when both pairs are held. */
int tr5_inventory_puzzle_result(const Tr5Motion *w, int id) {
    if (id < 184 || id > 187)
        return 0;
    int first = id & ~1;
    const int *inventory = w->objects->inventory;
    return inventory[first] && inventory[first + 1] ? 174 + (first - 184) / 2 : 0;
}
int tr5_inventory_combine_puzzle(Tr5Motion *w, int id) {
    int result = tr5_inventory_puzzle_result(w, id);
    if (!result)
        return 0;
    w->objects->inventory[id] = w->objects->inventory[id ^ 1] = 0;
    w->objects->inventory[result] = 1;
    return result;
}
int tr5_inventory_add(Tr5Motion *w, Tr5Player *p, int object) {
    object = (int16_t)object;
    if (tr5_inventory_add_equipment(w, p, object, w->objects->script.file_id))
        return 1;
    if ((object >= 172 && object <= 179) || object == 235) {
        w->objects->inventory[object] = (int8_t)(w->objects->inventory[object] + 1);
        return 1;
    }
    if ((object >= 180 && object <= 234) || object == 240) {
        w->objects->inventory[object] = 1;
        if (object == 223) {

            p->secrets_level++;
            p->secrets_total++;
            int f = w->objects->script.file_id;
            if (f >= 1 && f <= 3)
                p->secrets_arc[0]++;
            else if (f >= 4 && f <= 7)
                p->secrets_arc[2]++;
            else if (f >= 8 && f <= 10)
                p->secrets_arc[1]++;
            else if (f >= 11 && f <= 14)
                p->secrets_arc[3]++;
        }
        return 1;
    }
    if (object == 236 || object == 237) {
        w->objects->inventory[236] = object == 236;
        w->objects->inventory[237] = object == 237 ? 2 : 0;
        return 1;
    }
    return 0;
}
int tr5_inventory_remove(Tr5Motion *w, Tr5Player *p, int object, int *holster) {
    object = (int16_t)object;
    if (tr5_inventory_remove_equipment(w, p, object, holster))
        return 1;
    if ((object >= 172 && object <= 235) || object == 240) {
        w->objects->inventory[object] = 0;
        return 1;
    }
    if (object == 236 || object == 237) {
        w->objects->inventory[236] = w->objects->inventory[237] = 0;
        return 1;
    }
    return 0;
}
/* Inventory portion of InitialiseLara 473210. Movement/mesh initialization
   remains separate. Carry preserves inventory, not the prior weapon pose. */
void tr5_inventory_carry(Tr5Motion *w, Tr5Player *p, const Tr5Motion *previous, const Tr5Player *old) {
    p->weapon = old->weapon;
    p->secrets_total = old->secrets_total;
    p->medipacks_used = old->medipacks_used;
    memcpy(p->secrets_arc, old->secrets_arc, sizeof p->secrets_arc);
    memcpy(w->objects->inventory, previous->objects->inventory, sizeof w->objects->inventory);
    tr5_inventory_start(w, p, 1);
}

void tr5_inventory_start(Tr5Motion *w, Tr5Player *p, int carry) {
    const Tr5InventoryScript *script = &w->objects->script;
    struct Tr5Equipment old = p->weapon;
    memset(&p->weapon, 0, sizeof p->weapon);
    struct Tr5Equipment *g = &p->weapon;
    if (carry) {
        memcpy(g->owned, old.owned, sizeof g->owned);
        memcpy(g->ammo, old.ammo, sizeof g->ammo);
    } else
        memset(w->objects->inventory, 0, sizeof w->objects->inventory);
    p->holster = 14;
    p->hand_objects[0] = p->hand_objects[1] = 0;
    p->gun_status = 0;
    p->health = 1000;
    for (int j = 0; j < script->num_grants; j++)
        tr5_inventory_add(w, p, script->definitions[script->grants[j]].object);
    int pistol = w->objects->loaded[334] > 0, hk = w->objects->loaded[345] > 0;
    int selected = !(script->script_flags & 1) && pistol ? 1 : 0;
    if ((script->script_flags & 128) && hk && (g->owned[5] & 1))
        selected = 5;
    g->type = g->requested = g->last = selected;
    if (pistol)
        g->owned[1] = 9;
    w->objects->inventory[352] = 1;
    if (!carry) {
        w->objects->inventory[350] = 3;
        w->objects->inventory[349] = 1;
        if (w->objects->loaded[355] > 0)
            w->objects->inventory[355] = 3;
    }
    g->ammo[1] = -1;
    for (int j = 0; j < script->num_removals; j++)
        tr5_inventory_remove(w, p, script->definitions[script->removals[j]].object, &p->holster);
    int f = w->objects->script.file_id;
    if (f == 6) {
        tr5_start_dive(w, p);
        w->objects->inventory[172] = 10;
    } else if (f == 5)
        for (int j = 172; j <= 231; j++)
            w->objects->inventory[j] = 0;
    else if (f == 7) {
        w->objects->inventory[172] = 0;
        for (int j = 220; j <= 223; j++)
            w->objects->inventory[j] = 0;
    } else if (f == 12) {
        w->objects->inventory[220] = w->objects->inventory[174] = w->objects->inventory[175] = 0;
    } else if (f == 14)
        w->objects->inventory[221] = 0;
    if (f >= 11 && f <= 14)
        w->objects->inventory[235] = w->objects->inventory[236] = w->objects->inventory[237] = 0;
    w->objects->inventory[223] = 0;
    static const int objects[7] = {0, 334, 347, 336, 338, 345, 341};
    for (int k = 1; k <= 6; k++)
        w->objects->inventory[objects[k]] = (g->owned[k] & 1) != 0;
    g->owns_pistols = (g->owned[1] & 1) != 0;
}
/* Weapon branch of inventory dispatch 46371f..463a67. The caller already
   selected an owned inventory item. Full weapon gameplay is wired separately. */
int tr5_inventory_select_weapon(Tr5Player *p, int object) {
    int type = object == 334   ? 1
               : object == 336 ? 3
               : object == 338 ? 4
               : object == 347 ? 2
               : object == 345 ? 5
               : object == 341 ? 6
                               : 0;
    if (!type)
        return 0;
    if (p->water_status != 0 && p->water_status != 4) {
        p->selected_inventory = object;
        return 1;
    }
    if (type != 1 && type != 3) {
        if (p->gun_status == 1)
            return 0;
        switch (p->state) {
        case 80:
        case 81:
        case 84:
        case 85:
        case 86:
        case 88:
        case 71:
        case 105:
        case 106:
            return 0;
        }
    }
    p->weapon.requested = type;
    if (!p->gun_status && p->weapon.type == type)
        p->gun_status = 2;
    return 1;
}
int tr5_inventory_use(Tr5Motion *w, Tr5Player *p, int object) {
    if (object < 0 || object >= 465 || w->objects->inventory[object] == 0)
        return 0;
    /* 4636ec uses the inventory entry directly, bypassing the Sprint timer. */
    if (object == 172 && w->objects->script.file_id == 6)
        return tr5_release_decoy(w, p);
    /* Root 463895..46395d: poison permits use even outside ordinary health
       bounds; the signed health addition occurs before the upper clamp. */
    if (object == 349 || object == 350) {
        if ((p->health <= 0 || p->health >= 1000) && !p->poison)
            return 0;
        if (w->objects->inventory[object] != -1)
            w->objects->inventory[object] = (int16_t)(w->objects->inventory[object] - 1);
        p->poison_target = 0;
        p->health = (int16_t)(p->health + (object == 350 ? 500 : 1000));
        if (p->health > 1000)
            p->health = 1000;
        p->medipacks_used++;
        if (p->nsounds < 16)
            p->sounds[p->nsounds++] = 116;
        return 1;
    }
    if (w->objects->inventory[object] < 0)
        return 0;
    if (object == 334 || object == 336 || object == 347 || object == 338 || object == 341 || object == 345)
        return tr5_inventory_select_weapon(p, object);
    if (object >= 172 && object <= 241) {
        p->selected_inventory = object;
        return 1;
    }
    return 0;
}
int tr5_inventory_revolver_sight(Tr5Motion *w, Tr5Player *p, int detach) {
    if (!(p->weapon.owned[2] & 1))
        return 0;
    if (detach) {
        if (!(p->weapon.owned[2] & 4))
            return 0;
        p->weapon.owned[2] &= ~4;
        w->objects->inventory[351] = 1;
    } else {
        if (!w->objects->inventory[351] || (p->weapon.owned[2] & 4))
            return 0;
        p->weapon.owned[2] |= 4;
        w->objects->inventory[351] = 0;
    }
    if (p->gun_status && p->weapon.type == 2) {
        tr5_small_weapon_meshes(p, 4);
        tr5_small_weapon_meshes(p, 1);
    }

    return 1;
}
