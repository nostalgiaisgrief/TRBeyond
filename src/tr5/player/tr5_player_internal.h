#ifndef TR5_PLAYER_INTERNAL_H
#define TR5_PLAYER_INTERNAL_H
#include "tr5_player.h"
static inline int mul_shift(int a, int b, int shift) { return (int32_t)((uint32_t)a * (uint32_t)b) >> shift; }
static inline int clamp(int a, int lo, int hi) { return a < lo ? lo : a > hi ? hi : a; }
void tr5_suit_air(Tr5Player *p);
void tr5_set_animation(const Tr5Motion *w, Tr5Player *p, int a);
Tr5Query tr5_ahead_query(const Tr5Motion *w, const Tr5Player *p, int angle, int distance, int height);
void tr5_turn_control(Tr5Player *p, unsigned input, int limit);
int tr5_door(const Tr5Motion *w, const Tr5Sector *s);
unsigned tr5_floor_data(const Tr5Motion *w, const Tr5Sector *s, int x, int z);
int tr5_triangle_portal(const Tr5Motion *w, const Tr5Sector *s, int x, int z, int ceiling);
Tr5Sector *tr5_sector_at(const Tr5Motion *w, int room, int x, int z, int edge, int *index);
Tr5Contact tr5_contact_radius(const Tr5Motion *w, const Tr5Player *p, const Tr5Player *old, int height,
                              int down, int up, int ceiling, int flags, int r);
void tr5_shift_player(Tr5Player *p, Tr5Contact *c);
int tr5_cardinal_yaw(int angle, int tolerance, int *aligned);
int tr5_ladder_face(const Tr5Motion *w, const Tr5Player *p);
int tr5_vault_control(const Tr5Motion *w, Tr5Player *p, unsigned input);
void tr5_player_collision(const Tr5Motion *w, Tr5Player *p, const Tr5Player *old, unsigned input);
void tr5_static_collisions(const Tr5Motion *w, Tr5Player *p, Tr5Player *old);
Tr5Contact tr5_contact(const Tr5Motion *, const Tr5Player *, const Tr5Player *, int, int, int, int, int);
uint16_t tr5_word(const Tr5Motion *w, unsigned i);
int tr5_floor_shape(int t);
int tr5_ceiling_shape(int t);
void tr5_animation_only(const Tr5Motion *w, Tr5Player *p, int a);
int tr5_best_bound(const Tr5Motion *, const Tr5Player *, int);
int tr5_frame_bound(const Tr5Motion *w, const Tr5Player *p, int component);
int tr5_anim_speed(const Tr5Animation *a, int frame);
const Tr5Animation *tr5_advance_frame(const Tr5Motion *, Tr5Player *);
#endif
