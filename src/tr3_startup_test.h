static int startup_test_capture(const char *path,int w,int h){
 unsigned char *pixels=malloc((size_t)w*h*3);if(!pixels)return 0;
 glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels);
 FILE *f=fopen(path,"wb");if(!f){free(pixels);return 0;}fprintf(f,"P6\n%d %d\n255\n",w,h);
 int ok=1;for(int y=h-1;y>=0;y--)if(fwrite(pixels+(size_t)y*w*3,3,w,f)!=(size_t)w)ok=0;
 fclose(f);free(pixels);return ok;
}
int tr3_startup_test(int w,int h){
#define CHECK_START(x) do{if(!(x)){fprintf(stderr,"FAIL startup line %d: %s\n",__LINE__,#x);return 0;}}while(0)
 tr3_title_end();CHECK_START(tr3_title_launch(1));
 CHECK_START(home_phase==HOME_STARTUP && !music);
 for(int i=0;i<300;i++)tr3_title_tick(0);
 CHECK_START(startup_stage==START_LEGAL_IN && startup_frame==0);
 for(int i=0;i<33;i++){tr3_title_draw(w,h);tr3_title_presented(1);}
 CHECK_START(startup_stage==START_LEGAL_WAIT);
 tr3_title_draw(w,h);CHECK_START(startup_test_capture("work/tr3-startup-legal.ppm",w,h));
 for(int i=0;i<100;i++)tr3_title_tick(1);
 CHECK_START(startup_stage==START_LEGAL_WAIT);
 tr3_title_tick(0);tr3_title_tick(1);CHECK_START(startup_stage==START_LEGAL_OUT);
 for(int i=0;i<33;i++){tr3_title_draw(w,h);tr3_title_presented(1);}
 CHECK_START(startup_stage==START_LOGO && startup_movie && startup_audio && !music);
 tr3_title_draw(w,h);CHECK_START(startup_started && startup_info.width==320 && startup_info.height==240);
 unsigned held=1;tr3_controls_poll(1,&held);
 tr3_controls_key(VK_SPACE,0,1);CHECK_START(tr3_controls_poll(1,&held)==1 && !held);tr3_controls_key(VK_SPACE,0,0);tr3_controls_poll(1,&held);
 tr3_controls_key(VK_ESCAPE,0,1);CHECK_START((tr3_controls_poll(1,&held)&2) && !held);tr3_controls_key(VK_ESCAPE,0,0);tr3_controls_poll(1,&held);
 tr3_title_tick(1);CHECK_START(startup_stage==START_LOGO);
 startup_movie_advance(startup_info.frames/2);tr3_title_draw(w,h);CHECK_START(glGetError()==GL_NO_ERROR);
 CHECK_START(startup_test_capture("work/tr3-startup-logo.ppm",w,h));
 tr3_title_tick(2);CHECK_START(startup_stage==START_INTRO && startup_movie && startup_audio);
 tr3_title_draw(w,h);CHECK_START(startup_info.height==160);
 startup_movie_advance(startup_info.frames/2);tr3_title_draw(w,h);CHECK_START(glGetError()==GL_NO_ERROR);
 CHECK_START(startup_test_capture("work/tr3-startup-intro.ppm",w,h));
 startup_movie_advance(startup_info.frames);CHECK_START(startup_stage==START_TITLE_IN && !startup_movie && !startup_audio && !music);
 for(int i=0;i<33;i++){tr3_title_draw(w,h);tr3_title_presented(1);}
 CHECK_START(home_phase==HOME_TITLE && music && !startup_texture);
 for(int i=0;i<32;i++)tr3_title_tick(0);
 tr3_title_tick(TOMB_RING_SELECT);CHECK_START(ng_page==NG_PASSPORT);
 tr3_title_end();CHECK_START(tr3_title_launch(0));
 for(int i=0;i<33;i++){tr3_title_draw(w,h);tr3_title_presented(1);}
 for(int i=0;i<299;i++)tr3_title_tick(0);
 CHECK_START(startup_stage==START_LEGAL_WAIT);tr3_title_tick(0);CHECK_START(startup_stage==START_LEGAL_OUT);
 for(int i=0;i<33;i++){tr3_title_draw(w,h);tr3_title_presented(1);}
 CHECK_START(startup_stage==START_LOGO && !startup_audio);
 startup_movie_advance(startup_info.frames);CHECK_START(startup_stage==START_INTRO);
 tr3_title_tick(2);CHECK_START(startup_stage==START_TITLE_IN);
 tr3_title_end();CHECK_START(!startup_movie && !startup_audio && !startup_texture);
 CHECK_START(tr3_title_begin(0));CHECK_START(home_phase==HOME_TITLE);
 tr3_title_draw(w,h);CHECK_START(glGetError()==GL_NO_ERROR);
 fprintf(stderr,"PASS original startup order, 33 presentations per fade, five-second legal hold, held-input release, skip scope, natural movie completion, audio cleanup and title re-entry\n");return 1;
#undef CHECK_START
}
