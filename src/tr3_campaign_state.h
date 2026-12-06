#ifndef TR3_CAMPAIGN_STATE_H
#define TR3_CAMPAIGN_STATE_H
typedef struct {uint32_t ticks,shots,hits,distance;uint16_t kills;uint8_t secrets,medipacks;} Tr3Statistics;
typedef struct {int pistols,gun,small,large,flares,crystals;int owned[7],ammo[7],boxes[7];Tr3Statistics history[32];} Tr3Carry;
#endif
