#ifndef TR4_CUTSCENE_H
#define TR4_CUTSCENE_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
 const uint8_t *packed;
 size_t readable;
 uint16_t words,index,remaining;
 int16_t repeated;
 uint8_t width,literal;
} Tr4GCutAxis;
typedef struct {int16_t value[3];Tr4GCutAxis axis[3];} Tr4GCutNode;
typedef struct {int object,count;Tr4GCutNode nodes[32];} Tr4GCutTrack;
typedef struct {
 int id,frame,frames,actor_count,origin[3],audio;
 Tr4GCutTrack camera,actors[10];
} Tr4GCutClip;
typedef struct {
 const uint8_t *archive;size_t archive_bytes;
 Tr4GCutClip clip;
 int phase,next_frame,fade,target_fade,fade_done,return_fade,bars,target_bars,old_camera;
 int camera_room;
 int lara_mouth,guide_mouth,lara_talk_toggle,guide_talk_toggle;
} Tr4GCutFlow;

/* The caller owns the uncompressed archive for the lifetime of the clip. */
int tr4g_cut_open(Tr4GCutClip *clip,const uint8_t *archive,size_t bytes,int id);
int tr4g_cut_advance(Tr4GCutClip *clip);
#endif
