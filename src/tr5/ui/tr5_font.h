#ifndef TR5_FONT_H
#define TR5_FONT_H
#include "../render/tr5_scene.h"
typedef struct {
    float u, v;
    int16_t w, h, y;
    uint8_t top, bottom;
} Tr5Glyph;
typedef struct {
    GLuint texture;
    Tr5Glyph glyphs[94];
} Tr5Font;
int tr5_font_read(Tr5Font *, FILE *);
void tr5_font_free(Tr5Font *);
void tr5_text_draw(const Tr5Font *, unsigned, float, float, const char *, int, int);
#endif
