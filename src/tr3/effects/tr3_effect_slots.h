/* InitialiseFXArray / CreateEffect / KillEffect: 43b100 / 43b130 / 43b1a0. */
#ifndef TR3_EFFECT_SLOTS_H
#define TR3_EFFECT_SLOTS_H
#include "../world/tr3_active_list.h"
#define TR3_EFFECT_COUNT 50
typedef struct {Tr3ActiveList active;int free_head,free_next[TR3_EFFECT_COUNT],object[TR3_EFFECT_COUNT];} Tr3EffectSlots;
static void tr3_effect_slots_init(Tr3EffectSlots *s){tr3_active_init(&s->active);s->free_head=0;for(int i=0;i<TR3_EFFECT_COUNT;i++)s->free_next[i]=i+1<TR3_EFFECT_COUNT?i+1:-1;}
static int tr3_effect_slot_create(Tr3EffectSlots *s){int i=s->free_head;if(i<0)return -1;s->free_head=s->free_next[i];tr3_active_add(&s->active,i);return i;}
static void tr3_effect_slot_kill(Tr3EffectSlots *s,int i){if(!s->active.linked[i])return;tr3_active_remove(&s->active,i);s->free_next[i]=s->free_head;s->free_head=i;}
#endif
