#include "gamepad.h"
#include "../../shared/ui/menu_actions.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(GAMEPAD_RT<64,"Pad bindings require a 64-bit mask");

uint64_t gamepad_buttons(SDL_Gamepad *pad,unsigned policy){
    uint64_t raw=0;
    for(int i=0;i<SDL_GAMEPAD_BUTTON_COUNT;i++){
        if((policy&PAD_SKIP_STICK_BUTTONS) &&
           (i==SDL_GAMEPAD_BUTTON_LEFT_STICK || i==SDL_GAMEPAD_BUTTON_RIGHT_STICK))continue;
        if(SDL_GetGamepadButton(pad,(SDL_GamepadButton)i))raw|=UINT64_C(1)<<i;
    }
    if(SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFT_TRIGGER)>8192)raw|=UINT64_C(1)<<GAMEPAD_LT;
    if(SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)>8192)raw|=UINT64_C(1)<<GAMEPAD_RT;
    return raw;
}

void gamepad_poll_devices(void){
    SDL_Event event;
    while(SDL_PollEvent(&event)){}
    SDL_UpdateGamepads();
}

/* The caller owns the first active device. Keep idle handles out of the session. */
SDL_Gamepad *gamepad_find_active(unsigned policy){
    int count=0;
    SDL_JoystickID *ids=SDL_GetGamepads(&count);
    SDL_Gamepad *found=NULL;
    for(int i=0;i<count;i++){
        SDL_Gamepad *pad=SDL_OpenGamepad(ids[i]);
        if(!pad)continue;
        if(gamepad_buttons(pad,policy) || ((policy&PAD_CLAIM_ON_AXIS) &&
           (abs(SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTX))>8192 ||
            abs(SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTY))>8192 ||
            abs(SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_RIGHTX))>8192 ||
            abs(SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_RIGHTY))>8192))){
            found=pad;
            break;
        }
        SDL_CloseGamepad(pad);
    }
    SDL_free(ids);
    return found;
}

PadDevice pad_devices[16];
SDL_Gamepad *pad_active;
int pad_initialized;
void pad_silence(void){if(pad_active)SDL_RumbleGamepad(pad_active,0,0,0);}
void pad_open(SDL_JoystickID id){
 for(int i=0;i<16;i++)if(pad_devices[i].id==id)return;
 if(!SDL_IsGamepad(id))return;
 for(int i=0;i<16;i++)if(!pad_devices[i].handle){SDL_Gamepad *p=SDL_OpenGamepad(id);if(p)pad_devices[i]=(PadDevice){.handle=p,.id=id};return;}
}
void pad_init(void){
 if(!SDL_InitSubSystem(SDL_INIT_GAMEPAD)){fprintf(stderr,"Gamepads unavailable: %s\n",SDL_GetError());return;}
 pad_initialized=1;int n=0;SDL_JoystickID *ids=SDL_GetGamepads(&n);for(int i=0;i<n;i++)pad_open(ids[i]);SDL_free(ids);
}
void pad_close(void){
 pad_silence();for(int i=0;i<16;i++)if(pad_devices[i].handle)SDL_CloseGamepad(pad_devices[i].handle);
 memset(pad_devices,0,sizeof pad_devices);pad_active=NULL;if(pad_initialized)SDL_QuitSubSystem(SDL_INIT_GAMEPAD);pad_initialized=0;
}
/* Start a direction at 60%, release below 40%. Lock the dominant axis
   until neutral so diagonal stick noise cannot change the selected row. */
unsigned menu_pad_poll(MenuPad *state,SDL_Gamepad *pad,uint64_t buttons,MenuBindings bindings){
    int x=pad?SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTX):0;
    int y=pad?SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTY):0;
    int ax=x<0?-x:x,ay=y<0?-y:y;
    if((state->stick==TOMB_RING_LEFT && x>-13107) ||
       (state->stick==TOMB_RING_RIGHT && x<13107) ||
       (state->stick==TOMB_MENU_UP && y>-13107) ||
       (state->stick==TOMB_MENU_DOWN && y<13107)){
        state->stick=0;
        state->wait_neutral=1;
    }
    if(ax<13107 && ay<13107)state->wait_neutral=0;
    if(!state->wait_neutral && !state->stick && (ax>=19661 || ay>=19661))
        state->stick=ax>ay?(x<0?TOMB_RING_LEFT:TOMB_RING_RIGHT):(y<0?TOMB_MENU_UP:TOMB_MENU_DOWN);
    unsigned result=state->stick;
    static const int codes[]={SDL_GAMEPAD_BUTTON_DPAD_UP,SDL_GAMEPAD_BUTTON_DPAD_DOWN,
        SDL_GAMEPAD_BUTTON_DPAD_LEFT,SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
        SDL_GAMEPAD_BUTTON_SOUTH,SDL_GAMEPAD_BUTTON_EAST,
        SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER};
    static const unsigned bits[]={TOMB_MENU_UP,TOMB_MENU_DOWN,TOMB_RING_LEFT,TOMB_RING_RIGHT,
        TOMB_RING_SELECT,TOMB_RING_BACK,TOMB_MENU_PREV,TOMB_MENU_NEXT};
    for(int i=0;i<8;i++){
        uint64_t button=menu_button(codes[i]);
        if(buttons&button)result|=bits[i];
        buttons&=~button;
    }
    const uint64_t custom[]={bindings.up,bindings.down,bindings.left,bindings.right,bindings.confirm,bindings.back};
    for(int i=5;i>=0;i--){
        if(custom[i] && (buttons&custom[i])==custom[i]){
            result|=bits[i];
            buttons&=~custom[i];
        }
    }
    return result;
}
unsigned menu_repeat(MenuPad *state,unsigned held,uint64_t now){
    unsigned directions=TOMB_MENU_DIRECTIONS;
    unsigned pressed=held&~state->previous;
    if((held^state->previous)&directions)state->repeat_at=now+350;
    else if((held&directions) && now>=state->repeat_at){
        pressed|=held&directions;
        state->repeat_at=now+100;
    }
    state->previous=held;
    return pressed;
}
unsigned launcher_pad(void){
    if(!pad_initialized)return 0;
    SDL_Event e;while(SDL_PollEvent(&e))if(e.type==SDL_EVENT_GAMEPAD_ADDED)pad_open(e.gdevice.which);
    unsigned input=0;
    for(int i=0;i<16;i++){
        PadDevice *d=pad_devices+i;if(!d->handle)continue;
        if(!SDL_GamepadConnected(d->handle)){SDL_CloseGamepad(d->handle);memset(d,0,sizeof *d);continue;}
        SDL_Gamepad *p=d->handle;
        input|=menu_pad_poll(&d->menu,p,gamepad_buttons(p,0),(MenuBindings){0});
    }
    return input;
}
