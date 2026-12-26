/* Fit into the original 4:3 playback area, then contain the source within it. */
static void media_extent(int screen_w,int screen_h,int source_w,int source_h,int *w,int *h){
 int area_w=screen_w,area_h=screen_w*3/4;if(area_h>screen_h){area_h=screen_h;area_w=screen_h*4/3;}
 *w=area_w;*h=area_w*source_h/source_w;if(*h>area_h){*h=area_h;*w=area_h*source_w/source_h;}
}
static void media_picture_gain(GLuint texture,int source_w,int source_h,float gain){
 glViewport(0,0,width,height);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);menu_flat();glDisable(GL_BLEND);glDisable(GL_CULL_FACE);
 int vw,vh;media_extent(width,height,source_w,source_h,&vw,&vh);glViewport((width-vw)/2,(height-vh)/2,vw,vh);
 glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,texture);glColor3f(gain,gain,gain);glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2i(0,0);glTexCoord2f(1,0);glVertex2i(640,0);glTexCoord2f(1,1);glVertex2i(640,480);glTexCoord2f(0,1);glVertex2i(0,480);glEnd();
}
static void media_picture(GLuint texture,int source_w,int source_h){media_picture_gain(texture,source_w,source_h,1);}
typedef struct LegalFade {int phase;double elapsed;} LegalFade;
static void legal_advance(LegalFade *fade,double dt,int skip){
 /* 454c14: 30-step palette fade in; 44c486: 10-step fade to black.
    450cb0 paces each palette step at two 60 Hz ticks. */
 const double duration[]={1,3,10.0/30};
 if(fade->phase==1 && skip){fade->phase=2;fade->elapsed=0;return;}
 fade->elapsed+=dt;
 while(fade->phase<3 && fade->elapsed+1e-9>=duration[fade->phase]){
  fade->elapsed=fmax(0,fade->elapsed-duration[fade->phase]);fade->phase++;
  if(fade->phase==1 && skip){fade->phase=2;fade->elapsed=0;break;}
 }
}
static float legal_gain(const LegalFade *fade){
 int step=(int)floor(fade->elapsed*30+1e-7);
 return fade->phase==0?clamp(step,0,30)/30.f:fade->phase==1?1:fade->phase==2?1-clamp(step,0,10)/10.f:0;
}
static int legal_present(int test,const char *shot){
 GLuint picture=0;if(!picture_load("DATA/LEGAL.PCX",&picture))return 0;
 /* 454be2: legal.pcx; 454c1d: Wait(180,1). Timer 4566fa uses 1/60 s. */
 LARGE_INTEGER frequency,last,now;QueryPerformanceFrequency(&frequency);QueryPerformanceCounter(&last);LegalFade fade={0};int ok=1;
 intro_active=2;intro_skip=0;pad_previous=~0u;
 while(running && fade.phase<3){
  int focused=pump();QueryPerformanceCounter(&now);double dt=(double)(now.QuadPart-last.QuadPart)/frequency.QuadPart;last=now;
  if(focused || test || shot){
   media_picture_gain(picture,4,3,shot?1:legal_gain(&fade));if(shot)ok=capture_image(shot);SwapBuffers(host->dc);if(shot)break;
   legal_advance(&fade,test?1.0/30:dt,intro_skip);
  }
  if(!test)MsgWaitForMultipleObjectsEx(0,NULL,8,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
 }
 glDeleteTextures(1,&picture);intro_active=intro_skip=0;ring_held_key=0;pad_previous=~0u;
 glViewport(0,0,width,height);glClear(GL_COLOR_BUFFER_BIT);SwapBuffers(host->dc);return ok;
}
/* 44cb40 shows CREDIT01..09 with cue 52, 450 ticks per picture at 60 Hz. */
static int credits_present(void){
 LARGE_INTEGER frequency;QueryPerformanceFrequency(&frequency);
 intro_active=2;intro_skip=0;pad_previous=~0u;
 static const struct {int gold,page;} sequence[]={
  {0,1},{0,2},{0,3},{0,4},{0,5},{0,6},{0,7},{0,8},{1,0},{1,7},{0,9}
 };
 int count=combined()?(int)(sizeof sequence/sizeof *sequence):gold_only()?10:9;
 for(int i=0;i<count && running;i++){
  int gold=combined()?sequence[i].gold:gold_only();
  int page=combined()?sequence[i].page:i+!gold;
  char path[32];snprintf(path,sizeof path,"DATA/CREDIT%02d.PCX",page);
  GLuint picture=0;
  if(!picture_load_from(campaign_root(gold),!gold && campaign_ps1(),path,&picture)){intro_active=0;return 0;}
  LARGE_INTEGER last,now;QueryPerformanceCounter(&last);double elapsed=0;
  intro_skip=0;
  while(running && !intro_skip && elapsed<1+7.5+10.0/30){
   int focused=pump();QueryPerformanceCounter(&now);
   tr2_audio_pause(!focused && !movie_test);
   if(focused || movie_test){
    elapsed+=movie_test?1:(double)(now.QuadPart-last.QuadPart)/frequency.QuadPart;
    double gain=elapsed<1?elapsed:elapsed<8.5?1:fmax(0,1-(elapsed-8.5)*3);
    media_picture_gain(picture,4,3,(float)gain);SwapBuffers(host->dc);
   }
   last=now;if(!movie_test)MsgWaitForMultipleObjectsEx(0,NULL,8,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
  }
  glDeleteTextures(1,&picture);
 }
 intro_active=intro_skip=0;pad_previous=~0u;return 1;
}
static int movie_play(const char *relative,int test){
 char path[MAX_PATH];asset_path(path,relative);TombMovie movie;if(!tomb_movie_open(&movie,path))return 0;
 WaveClip audio={0};int ok=1;GLuint texture=0;
 if(movie.audio_bytes){
  for(unsigned i=0;i+1<movie.audio_bytes;i+=2){int value=tr2_i16(movie.audio+i)*title_music/10;movie.audio[i]=(unsigned char)value;movie.audio[i+1]=(unsigned char)((unsigned)value>>8);}
  if(!wave_clip_open(&audio,movie.rate,movie.channels,16) ||
     !wave_clip_queue(&audio,movie.audio,movie.audio_bytes)){ok=0;goto done;}
 }
 glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 /* Linear filtering must not blend opposite edges of the movie frame. */
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812f /* GL_CLAMP_TO_EDGE */);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812f /* GL_CLAMP_TO_EDGE */);
 glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,(int)movie.width,(int)movie.height,0,GL_RGB,GL_UNSIGNED_BYTE,NULL);
 LARGE_INTEGER frequency,previous,now;QueryPerformanceFrequency(&frequency);QueryPerformanceCounter(&previous);double elapsed=0;unsigned last=~0u;int active=0;
 intro_active=1;intro_skip=0;
 while(running && !intro_skip){
  int focused=pump();QueryPerformanceCounter(&now);double dt=(double)(now.QuadPart-previous.QuadPart)/frequency.QuadPart;previous=now;
  if(active!=focused)wave_clip_active(&audio,focused);active=focused;
  if(!focused && !test){MsgWaitForMultipleObjectsEx(0,NULL,16,QS_ALLINPUT,MWMO_INPUTAVAILABLE);continue;}
  elapsed+=dt;double clock=elapsed;MMTIME time={0};time.wType=TIME_SAMPLES;
  if(audio.device && waveOutGetPosition(audio.device,&time,sizeof time)==MMSYSERR_NOERROR && time.wType==TIME_SAMPLES && !(audio.buffer.dwFlags&WHDR_DONE))clock=(double)time.u.sample/movie.rate;
  unsigned frame=test?(last==~0u?0:last==0?movie.frames/2:movie.frames-1):(unsigned)(clock*movie.numerator/movie.denominator);
  if(frame>=movie.frames)break;
  if(frame!=last){if(!tomb_movie_frame(&movie,frame)){ok=0;break;}glBindTexture(GL_TEXTURE_2D,texture);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,(int)movie.width,(int)movie.height,GL_RGB,GL_UNSIGNED_BYTE,movie.pixels);last=frame;}
  media_picture(texture,(int)movie.width,(int)movie.height);SwapBuffers(host->dc);
  if(test && frame==movie.frames-1)break;MsgWaitForMultipleObjectsEx(0,NULL,8,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
 }
done:
 intro_active=0;intro_skip=0;ring_held_key=0;pad_previous=~0u;
 wave_clip_close(&audio);
 if(texture)glDeleteTextures(1,&texture);tomb_movie_close(&movie);
 glViewport(0,0,width,height);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);SwapBuffers(host->dc);return ok;
}
