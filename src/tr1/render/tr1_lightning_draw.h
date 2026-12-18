#ifndef TR1_LIGHTNING_DRAW_H
#define TR1_LIGHTNING_DRAW_H
#include "../world/objects.h"

void tr1_lightning_reset(void);
void tr1_lightning_draw(const TombObjects *objects,const TombObject *o,const TombVisual *visual,
                        const int16_t *sine_table,uint64_t render_tick,int settings_detail,int settings_full_colour);
#endif
