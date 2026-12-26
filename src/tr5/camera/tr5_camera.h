#ifndef TR5_CAMERA_H
#define TR5_CAMERA_H
#include "../player/tr5_player.h"
typedef struct {
    int x, y, z, room;
} Tr5Point;
typedef struct {
    Tr5Point pos, target, old_target, ideal;
    int elevation, speed, invalid, snap;
    Tr5Player previous;
    int cached, previous_elevation;
    int was_look, look_pitch, look_yaw;
    Tr5Point look_ideal, look_target;
    Tr5Player look_previous;
} Tr5Camera;

void tr5_camera_tick(const Tr5Motion *, const Tr5Player *, Tr5Camera *);
void tr5_camera_reset(const Tr5Motion *, const Tr5Player *, Tr5Camera *);
#endif
