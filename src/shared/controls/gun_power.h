#ifndef TOMB_GUN_POWER_H
#define TOMB_GUN_POWER_H
/* Shared customisation arithmetic; callers retain game-specific damage and
   target rules. Mode zero must preserve the original damage exactly. */
static inline int gun_power_damage(unsigned mode,int base,int health){
    return mode==3 && health>0?health:base*(mode==1?2:mode==2?5:1);
}
static inline unsigned gun_power_cycle(unsigned options,unsigned shift,int backwards){
    unsigned mask=3u<<shift,mode=(options>>shift)&3u;
    return (options&~mask)|(((mode+(backwards?3u:1u))&3u)<<shift);
}
#endif
