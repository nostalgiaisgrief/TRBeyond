#ifndef BEYOND_GAMEPAD_H
#define BEYOND_GAMEPAD_H
#include <SDL3/SDL.h>
#include <stdint.h>
/* Trigger indices are part of the existing binding files. */
enum { GAMEPAD_LT=SDL_GAMEPAD_BUTTON_COUNT, GAMEPAD_RT };
enum { PAD_SKIP_STICK_BUTTONS=1, PAD_CLAIM_ON_AXIS=2 };
uint64_t gamepad_buttons(SDL_Gamepad *pad,unsigned policy);
void gamepad_poll_devices(void);
SDL_Gamepad *gamepad_find_active(unsigned policy);

#include "../../shared/ui/menu_actions.h"
typedef struct MenuPad {
    unsigned stick, previous;
    uint64_t repeat_at;
    int wait_neutral;
} MenuPad;
typedef struct MenuBindings {
    uint64_t up,down,left,right,confirm,back;
} MenuBindings;
static inline uint64_t menu_button(int code){
    return code>=0 && code<64 ? UINT64_C(1)<<code : 0;
}
unsigned menu_pad_poll(MenuPad *state,SDL_Gamepad *pad,uint64_t buttons,MenuBindings bindings);
unsigned menu_repeat(MenuPad *state,unsigned held,uint64_t now);
typedef struct PadDevice { SDL_Gamepad *handle; SDL_JoystickID id; uint64_t buttons; MenuPad menu; } PadDevice;
extern PadDevice pad_devices[16];
extern SDL_Gamepad *pad_active;
extern int pad_initialized;
void pad_silence(void);
void pad_open(SDL_JoystickID id);
void pad_init(void);
void pad_close(void);
unsigned launcher_pad(void);
#endif
