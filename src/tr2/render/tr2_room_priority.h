#ifndef TR2_ROOM_PRIORITY_H
#define TR2_ROOM_PRIORITY_H
#include "../data/tr2_level.h"

/* One priority per room face, quads followed by triangles. Caller frees. */
uint8_t *tr2_room_priorities(const Tr2Room *room);
#endif
