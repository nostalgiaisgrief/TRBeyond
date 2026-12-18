#ifndef TOMB_GLYPH_H
#define TOMB_GLYPH_H
#include <stdint.h>

typedef struct TombTextGlyph {
    int32_t glyph, x, y, scale_x, scale_y;
} TombTextGlyph;
typedef void (*TombTextDraw)(void *, const TombTextGlyph *);

#endif
