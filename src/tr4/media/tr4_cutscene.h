#ifndef TR4_TITLE_CUTSCENE_H
#define TR4_TITLE_CUTSCENE_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
 const uint8_t *packed;
 size_t readable;
 uint16_t words,index,remaining;
 int16_t repeated;
 uint8_t width,literal;
} TrCutAxis;
typedef struct {int16_t value[3];TrCutAxis axis[3];} TrCutNode;
typedef struct {int object,count;TrCutNode nodes[32];} TrCutTrack;
typedef struct {
 int id,frame,frames,actor_count,origin[3],audio;
 TrCutTrack camera,actors[10];
} TrCutClip;
typedef struct {
 const uint8_t *archive;size_t archive_bytes;
 TrCutClip clip;
 int phase,next_frame,fade,target_fade,fade_done,return_fade,bars,target_bars,old_camera;
 int camera_room;
} TrCutFlow;

/* The caller owns the uncompressed archive for the lifetime of the clip. */
int tr_cut_open_record(TrCutClip *,const uint8_t *,size_t,int id,int last);
int tr_cut_open(TrCutClip *clip,const uint8_t *archive,size_t bytes,int id);
int tr_cut_advance(TrCutClip *clip);
int tr_cut_extra_step(TrCutClip *clip);
#endif
