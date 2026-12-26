#ifndef TOMB_INVENTORY_CAROUSEL_H
#define TOMB_INVENTORY_CAROUSEL_H
#include <stdint.h>
typedef struct {
    int index, x, alpha;
} TombInventoryCell;
static inline uint16_t tomb_inventory_rest_angle(uint16_t angle) {
    if (!angle)
        return 0;
    unsigned value = angle, step = angle;
    if (angle > 32768) {
        step = (uint16_t)-angle;
        if (step < 1022)
            value = 1022;
        if (step > 16384)
            step = 16384;
        value = (uint16_t)(value + (step >> 3));
        if (value < 32768)
            value = 0;
    } else {
        if (step < 1022)
            value = 1022;
        if (step > 16384)
            step = 16384;
        value = (uint16_t)(value - (step >> 3));
        if (value > 32768)
            value = 0;
    }
    return (uint16_t)value;
}
/* TR5 PC 4613b4..461521 and 462ddc..462e38. TR4 PC 43ccf9..43cdbe and edge alpha 43cdbe..43ce97, 640px
 * reference width. */
static inline int tomb_inventory_layout(int count, int selected, int motion, TombInventoryCell out[8]) {
    if (count < 1 || count > 119)
        return 0;
    int first = count == 1 ? 0 : count == 2 ? -1 : count < 5 ? -2 : -3;
    int last = count <= 2 ? 0 : count < 5 ? 1 : 2;
    if (motion < 0)
        last++;
    int n = 0;
    for (int offset = first; offset <= last; offset++) {
        int alpha = 128;
        if (offset == first)
            alpha = motion >= 0 ? (motion * 128 >> 16) : 0;
        else if (offset == first + 1 && offset != last && motion < 0)
            alpha = 128 - (-motion * 128 >> 16);
        else if (offset == last)
            alpha = motion >= 0 ? 128 - (motion * 128 >> 16) : (-motion * 128 >> 16);
        if (first == 0 && last == 0)
            alpha = 128;
        out[n++] = (TombInventoryCell){(selected + offset + count * 2) % count,
                                       320 + offset * 160 + (count == 1 ? 0 : (motion * 160 >> 16)), alpha};
    }
    return n;
}
#endif
