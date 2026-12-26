#ifndef TR5_OBJECTS_INTERNAL_H
#define TR5_OBJECTS_INTERNAL_H
#include "tr5_objects.h"
#include "../player/tr5_player_internal.h"
void tr5_missile_step(const Tr5Motion *, Tr5Missile *, const Tr5Player *);
void tr5_launch_missile(Tr5Motion *, const Tr5Item *);
void tr5_effects_tick(Tr5Motion *, Tr5Player *);
void tr5_wave(Tr5Objects *, int, int, int, int, int, int, int, int, int);
void tr5_blood_rng(Tr5Motion *, int);
int tr5_missile_near(const Tr5Motion *, const Tr5Player *, const Tr5Missile *, int);
void tr5_impact(Tr5Objects *, int, int, int, int);
void tr5_shattered_triggers(Tr5Motion *, Tr5Player *);
void tr5_shot_scenery(Tr5Motion *, Tr5Player *, const Tr5Player *);
void tr5_statue_break(Tr5Motion *, Tr5Player *, int, int, int, int);
int tr5_trigger_active(Tr5Item *);
unsigned tr5_switch_targets(Tr5Motion *, Tr5Player *, unsigned[256]);
void tr5_fan_tick(Tr5Motion *, Tr5Item *, Tr5Player *);
void tr5_winch_tick(Tr5Motion *, Tr5Item *);
void tr5_trap_start(Tr5Motion *, Tr5Item *);
void tr5_marker_tick(Tr5Motion *, Tr5Item *);
void tr5_pedestal_tick(Tr5Motion *, Tr5Item *);
void tr5_shoot_switch(Tr5Motion *, Tr5Player *, Tr5Item *, int);
void tr5_wall_switch(Tr5Motion *, Tr5Item *);
void tr5_floor_trap_tick(Tr5Motion *, Tr5Item *);
void tr5_crane_init(Tr5Motion *, Tr5Item *);
void tr5_crane_tick(Tr5Motion *, const Tr5Player *);
void tr5_crane_contact(Tr5Motion *, Tr5Player *);
void tr5_spikes_tick(Tr5Motion *, Tr5Item *, Tr5Player *);
int tr5_is_door(int);
int tr5_is_pickup(int);
void tr5_item_animate(const Tr5Motion *, Tr5Item *);
void tr5_item_control(Tr5Motion *, Tr5Item *);
void tr5_trigger(Tr5Motion *, Tr5Player *, unsigned);
void tr5_trigger_heavy(Tr5Motion *, Tr5Player *, unsigned, int);
void tr5_flip(Tr5Motion *, int);
void tr5_tightrope_control(Tr5Motion *, Tr5Player *, unsigned);
void tr5_interact(Tr5Motion *, Tr5Player *, unsigned);
static inline int tr5_searchable(int object) { return object == 164 || object == 166 || object == 168; }
void tr5_search_control(Tr5Motion *, Tr5Player *, Tr5Item *);
#endif
