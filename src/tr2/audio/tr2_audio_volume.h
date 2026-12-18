#ifndef TR2_AUDIO_VOLUME_H
#define TR2_AUDIO_VOLUME_H
#include <math.h>
/* S_SetMasterVolume / S_CalculateSampleVolume (455510 / 455400).
   The 0..10 slider supplies 6*n+4. The result is DirectSound hundredths
   of a decibel, not a linear PCM multiplier; 459090 truncates toward zero. */
static inline int tr2_audio_decibels(int volume,int effects){
    return (int)(((double)volume*(6*effects+4)/2097152.0-1.0)*5000.0);
}
static inline double tr2_audio_gain(int volume,int effects){
    if(effects<=0 || volume<=0)return 0;
    return pow(10.0,tr2_audio_decibels(volume,effects)/2000.0);
}
#endif
