#ifndef TR3_PICTURE_FADE_H
#define TR3_PICTURE_FADE_H
/* Owned PC overlay 48c0a0, duration at 4ce40c; 48ada0 packs alpha. */
static inline int tr3_picture_alpha(int elapsed){return elapsed>=64?0:255-4*elapsed;}
static inline int tr3_picture_advance(int elapsed,int frame_ticks){
    return elapsed+(frame_ticks>10?2:frame_ticks);
}
#endif
