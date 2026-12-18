#ifndef BEYOND_WAVE_OUTPUT_H
#define BEYOND_WAVE_OUTPUT_H
#include <windows.h>
#include <mmsystem.h>

/* Select a runtime-supplied Windows endpoint, or NULL for the desktop default.
   A missing endpoint falls back to the default device. Existing outputs must
   be reopened after a route change. */
int tomb_sound_output_route(const wchar_t *endpoint);
unsigned tomb_sound_output_device(void);

/* A ready event enables event-driven streaming. NULL selects polling.
   The caller decides whether to retry on the default device. */
MMRESULT wave_open_pcm(HWAVEOUT *out,UINT device,unsigned rate,unsigned channels,unsigned bits,HANDLE ready);

/* One PCM buffer for modal playback. Queue while paused and keep the data
   alive until close. Close is safe after a partial open or queue failure. */
typedef struct WaveClip { HWAVEOUT device; WAVEHDR buffer; } WaveClip;
int wave_clip_open(WaveClip *,unsigned rate,unsigned channels,unsigned bits);
int wave_clip_queue(WaveClip *,const unsigned char *data,unsigned bytes);
void wave_clip_active(WaveClip *,int active);
void wave_clip_close(WaveClip *);
#endif
