#ifndef TR5_KEYBOARD_H
#define TR5_KEYBOARD_H
#include "../player/tr5_player.h"
#include <windows.h>

/* PC defaults 516c3c and combination handling 4a9895. */
static unsigned tr5_keyboard(void) {
    unsigned input = 0;
    static const struct {
        int key;
        unsigned action;
    } map[] = {{VK_UP, TR5_FORWARD},
               {VK_DOWN, TR5_BACK},
               {VK_LEFT, TR5_LEFT},
               {VK_RIGHT, TR5_RIGHT},
               {VK_CONTROL, TR5_ACTION},
               {VK_MENU, TR5_JUMP},
               {VK_SHIFT, TR5_WALK},
               {VK_HOME, TR5_ROLL},
               {VK_OEM_PERIOD, TR5_CROUCH},
               {VK_OEM_2, TR5_SPRINT},
               {VK_NUMPAD0, TR5_LOOK},
               {VK_DELETE, TR5_WALK | TR5_LEFT},
               {VK_NEXT, TR5_WALK | TR5_RIGHT}};
    for (unsigned i = 0; i < sizeof map / sizeof *map; i++)
        if (GetAsyncKeyState(map[i].key) & 0x8000)
            input |= map[i].action;
    if ((input & TR5_WALK) && !(input & (TR5_FORWARD | TR5_BACK))) {
        if (input & TR5_LEFT)
            input = (input & ~TR5_LEFT) | TR5_STEP_LEFT;
        else if (input & TR5_RIGHT)
            input = (input & ~TR5_RIGHT) | TR5_STEP_RIGHT;
    }
    if ((input & 3) == 3)
        input |= TR5_ROLL;
    if ((input & 12) == 12)
        input &= ~12u;
    return input;
}
#endif
