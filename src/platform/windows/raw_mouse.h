#ifndef BEYOND_RAW_MOUSE_H
#define BEYOND_RAW_MOUSE_H
#include <windows.h>

static inline int raw_mouse_register(HWND window){
    RAWINPUTDEVICE mouse={1,2,0,window};
    return RegisterRawInputDevices(&mouse,1,sizeof mouse);
}

static inline int raw_mouse_delta(LPARAM message,POINT *delta){
    RAWINPUT raw;
    UINT bytes=sizeof raw;
    if(GetRawInputData((HRAWINPUT)message,RID_INPUT,&raw,&bytes,sizeof(RAWINPUTHEADER))!=sizeof raw ||
       raw.header.dwType!=RIM_TYPEMOUSE || (raw.data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE))return 0;
    delta->x=raw.data.mouse.lLastX;
    delta->y=raw.data.mouse.lLastY;
    return 1;
}
#endif
