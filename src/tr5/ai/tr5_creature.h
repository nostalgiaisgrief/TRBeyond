#ifndef TR5_CREATURE_H
#define TR5_CREATURE_H
#include "../objects/tr5_objects.h"
enum {
    TR5_GUARD = 37,
    TR5_DOG = 41,
    TR5_GUNMAN = 45,
    TR5_DUAL_GUNMAN = 47,
    TR5_CREWMAN = 49,
    TR5_ARMED_CREW = 51,
    TR5_LION = 57,
    TR5_GLADIATOR = 59,
    TR5_STATUE = 61,
    TR5_SERPENT = 63,
    TR5_SUBMARINE = 81,
    TR5_SNIPER = 83,
    TR5_HOUND = 85,
    TR5_CHEF = 87
};
typedef struct {
    int distance, angle, ahead, bite, turn, reachable, enemy_facing, pitch;
} Tr5EnemyInfo;
void tr5_creature_aim(Tr5Item *, int, int, int, int);
int tr5_creature_turn(const Tr5Motion *, Tr5Player *, int, int, int);
void tr5_rome_boss_start(const Tr5Motion *, Tr5Item *);
void tr5_rome_boss_tick(Tr5Motion *, Tr5Item *, Tr5Player *);
void tr5_serpent_decide(Tr5Motion *, Tr5Item *, Tr5Player *, Tr5EnemyInfo);
void tr5_statue_decide(Tr5Motion *, Tr5Item *, Tr5Player *, Tr5EnemyInfo, int);
void tr5_spawn_trigger(Tr5Motion *, Tr5Item *, Tr5Player *);
int tr5_enemy_targetable(const Tr5Motion *, Tr5Item *, const Tr5Player *, Tr5EnemyInfo);
int tr5_rome_actor(int);
void tr5_rome_start(const Tr5Motion *, Tr5Item *);
void tr5_rome_tick(Tr5Motion *, Tr5Item *, Tr5Player *);
void tr5_creature_animation(const Tr5Motion *, Tr5Item *, int, int);
void tr5_creature_move(Tr5Motion *, Tr5Item *, int);
Tr5EnemyInfo tr5_enemy_info(const Tr5Motion *, Tr5Item *, const Tr5Player *);
void tr5_gunman_start(Tr5Item *);
void tr5_gunman_tick(Tr5Motion *, Tr5Item *, Tr5Player *);
int tr5_gunman_decide(Tr5Motion *, Tr5Item *, Tr5EnemyInfo, int);
void tr5_lion_decide(Tr5Motion *, Tr5Item *, Tr5Player *, Tr5EnemyInfo);
void tr5_gladiator_decide(Tr5Motion *, Tr5Item *, Tr5Player *, Tr5EnemyInfo);

int tr5_creature_enable(Tr5Objects *, Tr5Item *, int);
int tr5_creature_sight(const Tr5Motion *, const Tr5Player *, const Tr5Player *, int);
void tr5_submarine_tick(Tr5Motion *, Tr5Item *, Tr5Player *);
int tr5_release_decoy(Tr5Motion *, Tr5Player *);
void tr5_dive_tick(Tr5Motion *, Tr5Player *, unsigned);
void tr5_torpedo_step(const Tr5Motion *, Tr5Missile *, int, int, int);
void tr5_chef_tick(Tr5Motion *, Tr5Item *, Tr5Player *);
void tr5_chef_action(Tr5Motion *, Tr5Player *, unsigned);
static inline int tr5_guard_actor(int id) {
    return id == TR5_GUARD || id == TR5_CREWMAN || id == TR5_ARMED_CREW;
}
int tr5_armed_crew_decide(Tr5Motion *, Tr5Item *, Tr5EnemyInfo, int, int, int);
void tr5_guard_start(const Tr5Motion *, Tr5Item *);
void tr5_guard_tick(Tr5Motion *, Tr5Item *, Tr5Player *);
int tr5_sniper_decide(Tr5Motion *, Tr5Item *, int);
int tr5_guard_decide(Tr5Motion *, Tr5Item *, Tr5EnemyInfo, int, int, int, int);
void tr5_enemy_shoot(Tr5Motion *, Tr5Player *, Tr5EnemyInfo, int);
void tr5_guard_death(Tr5Motion *, Tr5Item *, const Tr5Player *);
void tr5_creature_release(Tr5Objects *, Tr5Item *);
void tr5_dog_start(const Tr5Motion *, Tr5Item *);
void tr5_hound_decide(Tr5Motion *, Tr5Item *, Tr5Player *, Tr5EnemyInfo, int);
void tr5_dog_tick(Tr5Motion *, Tr5Item *, Tr5Player *);
void tr5_dog_decide(Tr5Motion *, Tr5Item *, Tr5Player *, int, int);
int tr5_creature_same_zone(const Tr5Motion *, const Tr5Player *, const Tr5Player *);
int tr5_creature_route(const Tr5Motion *, const Tr5Player *, const Tr5Player *, int *, int *);
uint32_t tr5_item_touch(const Tr5Motion *, const Tr5Item *, const Tr5Item *, uint32_t *);
#endif
