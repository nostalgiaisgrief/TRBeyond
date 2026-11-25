#ifndef TR2_AUDIO_PITCH_H
#define TR2_AUDIO_PITCH_H
#include <stdint.h>
/* SLUS_004.37: normal pitch is 65536 (5b384..5b38c).
   Start voice 74a20..74a38 and update 74ae0..74af8 both calculate
   (pitch * 93) >> 13 for the SPU's 12-bit fractional sample step.
   The SPU consumes this at 44100 Hz; normal pitch = 744, or 8010.3515625 Hz.
   Old normalized PS1 WAVs incorrectly say 11025 Hz. Use original hardware
   pitch for either cache generation, rather than scaling its WAV header. */
static inline double tr2_ps1_sample_step(int pitch){
    return (((uint32_t)pitch*93u>>13)&0x3fffu)/4096.0;
}
#endif
