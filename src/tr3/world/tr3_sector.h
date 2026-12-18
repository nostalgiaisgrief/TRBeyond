#ifndef TR3_SECTOR_H
#define TR3_SECTOR_H
#include "../data/tr3_level.h"
typedef struct {int room,floor,ceiling;unsigned pit,sky;int tilt_x,tilt_z,climb,monkey,base_floor,base_ceiling,pit_split,sky_split,type;} Tr3Sector;

/* Returns the next horizontal room, or a negative value with the decoded sector in out. */
int tr3_decode_sector(const Tr3Level *l,const uint8_t *s,int room,int x,int z,
                      int horizontal,int base_floor,int death_height,Tr3Sector *out);
#endif
