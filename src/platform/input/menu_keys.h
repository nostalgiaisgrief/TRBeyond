#ifndef BEYOND_MENU_KEYS_H
#define BEYOND_MENU_KEYS_H
#include "../../shared/ui/menu_actions.h"
/* Windows virtual keys. TR2 identifies keypad Enter as VK_SEPARATOR. */
static inline unsigned menu_fixed_key(int key){
    switch(key){
    case VK_UP: case VK_NUMPAD8:return TOMB_MENU_UP;
    case VK_DOWN: case VK_NUMPAD2:return TOMB_MENU_DOWN;
    case VK_LEFT: case VK_NUMPAD4:return TOMB_RING_LEFT;
    case VK_RIGHT: case VK_NUMPAD6:return TOMB_RING_RIGHT;
    case VK_RETURN: case VK_SEPARATOR: case VK_CONTROL:
    case VK_LCONTROL: case VK_RCONTROL:return TOMB_RING_SELECT;
    case VK_ESCAPE: case VK_DECIMAL:return TOMB_RING_BACK;
    default:return 0;
    }
}
static inline unsigned menu_key_action(int key,int up,int down,int left,int right,int action,int inventory){
    unsigned fixed=menu_fixed_key(key);
    if(fixed || !key)return fixed;
    if(key==inventory)return TOMB_RING_BACK;
    if(key==action)return TOMB_RING_SELECT;
    if(key==up)return TOMB_MENU_UP;
    if(key==down)return TOMB_MENU_DOWN;
    if(key==left)return TOMB_RING_LEFT;
    return key==right?TOMB_RING_RIGHT:0;
}
#endif
