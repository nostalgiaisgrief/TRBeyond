#include "tr5_font.h"
#include <math.h>
#include <stdlib.h>
void tr5_font_free(Tr5Font *face) {
    if (face->texture)
        glDeleteTextures(1, &face->texture);
    face->texture = 0;
}
int tr5_font_read(Tr5Font *face, FILE *f) {
    uint8_t *pixels = malloc(262144);
    if (!pixels)
        return 0;
    int ok = fread(pixels, 262144, 1, f) && fread(face->glyphs, sizeof face->glyphs, 1, f);
    for (int i = 0; ok && i < 94; i++) {
        Tr5Glyph g = face->glyphs[i];
        ok = isfinite(g.u) && isfinite(g.v) && g.w >= 0 && g.w <= 64 && g.h >= 0 && g.h <= 64;
    }
    if (ok)
        face->texture = tr5_texture(pixels, 256, 256, 1);
    free(pixels);
    return ok && face->texture;
}
static float text_width(const Tr5Font *face, const char *s) {
    float w = 0;
    for (; *s; s++) {
        unsigned c = (uint8_t)*s;
        w += c >= 33 && c <= 126 ? face->glyphs[c - 33].w * 1.25f : 8;
    }
    return w;
}
void tr5_text_draw(const Tr5Font *face, unsigned menu_ticks, float x, float y, const char *s, int selected,
                   int enabled) {
    x -= text_width(face, s) * .5f;
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, face->texture);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    unsigned phase = (menu_ticks + 1) & 31;
    float pulse = (phase < 16 ? phase : 32 - phase) / 16.f;
    float brightness = enabled ? (selected ? pulse : 1.f) : .35f;
    for (; *s; s++) {
        unsigned c = (uint8_t)*s;
        if (c < 33 || c > 126) {
            x += 8;
            continue;
        }
        Tr5Glyph g = face->glyphs[c - 33];
        float y0 = y + g.y * 2.f, gw = g.w * 1.25f, gh = g.h * 2.f;
        glColor3f(brightness, brightness, brightness);
        glBegin(GL_QUADS);
        glTexCoord2f(g.u, g.v);
        glVertex2f(x, y0);
        glTexCoord2f(g.u + g.w / 256.f, g.v);
        glVertex2f(x + gw, y0);
        glTexCoord2f(g.u + g.w / 256.f, g.v + g.h / 256.f);
        glVertex2f(x + gw, y0 + gh);
        glTexCoord2f(g.u, g.v + g.h / 256.f);
        glVertex2f(x, y0 + gh);
        glEnd();
        x += gw;
    }
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
}
