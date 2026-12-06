#ifndef TR3_MOVIE_H
#define TR3_MOVIE_H
#include <stdint.h>
typedef struct Tr3Movie Tr3Movie;
typedef struct {
    int width,height,frames,fps,sample_rate,sample_frames;
    const int16_t *stereo;
    const uint8_t *rgb;
} Tr3MovieInfo;
Tr3Movie *tr3_movie_open(const char *path,Tr3MovieInfo *info);
int tr3_movie_next(Tr3Movie *movie);
void tr3_movie_close(Tr3Movie *movie);
#endif
