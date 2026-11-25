#ifndef DOUBLE_TAP_H
#define DOUBLE_TAP_H
/* Simulation-tick timing shared by both games; held inputs are not taps. */
static inline int double_tap(int down,int enabled,int *held,int *ticks){
    int edge=down && !*held;*held=down;
    if(!enabled){*ticks=0;return 0;}
    if(*ticks>0)--*ticks;
    if(!edge)return 0;
    if(!*ticks){*ticks=10;return 0;}
    *ticks=0;return 1;
}
#endif
