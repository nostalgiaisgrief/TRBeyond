#ifndef TR5_DIRECTOR_H
#define TR5_DIRECTOR_H
#include "tr5_camera.h"
#include "../../tr4/ui/tr4_title_camera.h"
#include "../../tr4/media/tr4_cutscene.h"
typedef struct {
    Tr4TitleCamera path;
    Tr4FlyRecord *records;
    int count, flying, locked, bars, fade, phase, health, air;
    TrCutClip clip;
    Tr5Player actor;
    Tr5Matrix pose[15];
    Tr5Hair hair;
    uint8_t *archive;
    size_t bytes;
    uint32_t masks[10];
    int32_t view[9];
} Tr5Director;
int tr5_director_init(Tr5Director *, const Tr5World *, const char *);
void tr5_director_free(Tr5Director *);
void tr5_director_tick(Tr5Director *, Tr5Motion *, Tr5Player *, Tr5Camera *, unsigned);
#endif
