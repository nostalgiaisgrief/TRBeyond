/* Owned PC startup: 48c21c legal picture, 32-step fades, Wait(300,1);
   TOMBPC startup script: FMV 2, FMV 3 (LOGO, INTR_ENG), END.
   483170 skips movies only on input bit 0x100 (Inventory/Escape). */
#include "../media/tr3_movie.h"
enum {START_LEGAL_IN,START_LEGAL_WAIT,START_LEGAL_OUT,START_LOGO,START_INTRO,START_TITLE_IN,START_SAIL,START_ANTARCTICA,START_ENDGAME};
static int startup_stage,startup_frame,startup_wait,startup_released,startup_presented;
static GLuint startup_texture;
static Tr3Movie *startup_movie;
static Tr3MovieInfo startup_info;
static SDL_AudioStream *startup_audio;
static Uint64 startup_started;
static void startup_close(void){
 if(startup_audio){SDL_DestroyAudioStream(startup_audio);startup_audio=NULL;}
 tr3_movie_close(startup_movie);startup_movie=NULL;
 glDeleteTextures(1,&startup_texture);startup_texture=0;startup_started=0;
}
static void startup_title(void){
 startup_close();startup_stage=START_TITLE_IN;startup_frame=0;startup_presented=0;loading_clock_reset=1;
}
static int startup_open_movie(int stage){
 startup_close();char path[MAX_PATH];const char *name=stage==START_ENDGAME?"fmv/ENDGAME.RPL":stage==START_ANTARCTICA?"fmv/CRSH_ENG.RPL":stage==START_SAIL?"fmv/SAIL_ENG.RPL":stage==START_LOGO?"fmv/LOGO.RPL":"fmv/INTR_ENG.RPL";
 if(!asset_path(path,name) || !(startup_movie=tr3_movie_open(path,&startup_info)) || !tr3_movie_next(startup_movie)){
  fprintf(stderr,"TR3 startup: cannot decode %s\n",name);startup_close();return 0;
 }
 glGenTextures(1,&startup_texture);glBindTexture(GL_TEXTURE_2D,startup_texture);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,startup_info.width,startup_info.height,0,GL_RGB,GL_UNSIGNED_BYTE,startup_info.rgb);
 if(play_audio && (audio_initialized || (audio_initialized=SDL_InitSubSystem(SDL_INIT_AUDIO)))){
  SDL_AudioSpec spec={SDL_AUDIO_S16,2,startup_info.sample_rate};
  startup_audio=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,NULL,NULL);
  if(startup_audio){SDL_SetAudioStreamGain(startup_audio,tr3_music_volume(sound_options.music)/255.f);SDL_PutAudioStreamData(startup_audio,startup_info.stereo,startup_info.sample_frames*4);SDL_FlushAudioStream(startup_audio);}
 }
 startup_stage=stage;startup_frame=0;startup_presented=0;loading_clock_reset=1;return 1;
}
static void credits_begin(void);
static void startup_next_movie(void){
 if(home_phase==HOME_LEVEL_MOVIE){startup_close();home_phase=HOME_LOAD_FADE_IN;loading_clock=loading_presented=0;loading_clock_reset=1;c_block_all();return;}
 if(home_phase==HOME_END_MOVIE){int final=startup_stage==START_ENDGAME;startup_close();if(final)credits_begin();else ending_stats();return;}
 int stage=startup_stage==START_LEGAL_OUT?START_LOGO:START_INTRO;
 if(startup_stage==START_INTRO){startup_title();return;}
 if(!startup_open_movie(stage)){
  if(stage==START_LOGO && startup_open_movie(START_INTRO))return;
  startup_title();
 }
}
int tr3_startup_begin(void){
 startup_close();char path[MAX_PATH];
 if(!asset_path(path,"pix/LEGAL.BMP") || !(startup_texture=load_picture_texture(path)))return 0;
 clear_home_sound();if(music){SDL_DestroyAudioStream(music);music=NULL;}SDL_free(music_pcm);music_pcm=NULL;music_size=0;
 home_phase=HOME_STARTUP;startup_stage=START_LEGAL_IN;startup_frame=startup_wait=startup_released=startup_presented=0;loading_clock_reset=1;
 c_block_all();return 1;
}
static void startup_movie_advance(int target){
 if(target>=startup_info.frames){startup_next_movie();return;}
 if(target<=startup_frame)return;
 while(startup_frame<target){if(!tr3_movie_next(startup_movie)){fprintf(stderr,"TR3 startup: truncated movie at frame %d\n",startup_frame);startup_next_movie();return;}startup_frame++;}
 glBindTexture(GL_TEXTURE_2D,startup_texture);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
 glTexSubImage2D(GL_TEXTURE_2D,0,0,0,startup_info.width,startup_info.height,GL_RGB,GL_UNSIGNED_BYTE,startup_info.rgb);
}
static void startup_tick(unsigned input){
 if(startup_stage==START_LEGAL_WAIT){
  /* Wait first drains any held input, then accepts a fresh press. Its entire
     release-and-press wait shares the same 300 ticks (five seconds). */
  if(!input)startup_released=1;
  if(++startup_wait>=300 || (startup_released && input)){startup_stage=START_LEGAL_OUT;startup_frame=0;startup_presented=0;}
 }else if(startup_movie){
  if(input&2){startup_next_movie();return;}
  if(startup_started)startup_movie_advance((int)((SDL_GetTicksNS()-startup_started)*startup_info.fps/1000000000));
 }
}
static void startup_draw(int w,int h){
 glViewport(0,0,w,h);glDisable(GL_SCISSOR_TEST);glDepthMask(GL_TRUE);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 int cw=w*3>h*4?h*4/3:w,ch=cw*3/4;
 int movie=startup_movie!=NULL;
 if(movie)ch=cw*startup_info.height/startup_info.width;
 glViewport((w-cw)/2,(h-ch)/2,cw,ch);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glMatrixMode(GL_MODELVIEW);glLoadIdentity();glEnable(GL_TEXTURE_2D);
 int brightness=255;
 if(startup_stage==START_LEGAL_IN || startup_stage==START_TITLE_IN)brightness=startup_frame>=32?255:startup_frame*8;
 else if(startup_stage==START_LEGAL_OUT)brightness=startup_frame>=32?0:255-startup_frame*8;
 glColor3ub((GLubyte)brightness,(GLubyte)brightness,(GLubyte)brightness);
 glBindTexture(GL_TEXTURE_2D,startup_stage==START_TITLE_IN?title_picture:startup_texture);
 /* GDI bitmaps are bottom-up; decoded RPL frames are top-down. */
 glBegin(GL_QUADS);glTexCoord2i(0,movie);glVertex2i(-1,-1);glTexCoord2i(1,movie);glVertex2i(1,-1);glTexCoord2i(1,!movie);glVertex2i(1,1);glTexCoord2i(0,!movie);glVertex2i(-1,1);glEnd();
 glViewport(0,0,w,h);startup_presented=1;
 if(movie && !startup_started){startup_started=SDL_GetTicksNS();if(startup_audio)SDL_ResumeAudioStreamDevice(startup_audio);}
}
static void startup_present(void){
 if(!startup_presented)return;startup_presented=0;
 if(startup_stage!=START_LEGAL_IN && startup_stage!=START_LEGAL_OUT && startup_stage!=START_TITLE_IN)return;
 if(++startup_frame<=32)return;
 if(startup_stage==START_LEGAL_IN){startup_stage=START_LEGAL_WAIT;startup_wait=startup_released=0;}
 else if(startup_stage==START_LEGAL_OUT)startup_next_movie();
 else{startup_close();home_phase=HOME_TITLE;c_block_all();tr3_title_ring_init(&title_ring,0);if(play_audio)start_music();play_home_effect_flags(111,-1,0,0,0,2);loading_clock_reset=1;}
}
