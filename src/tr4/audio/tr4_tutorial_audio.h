/* Original track IDs are resolved through the EXE's filename table at export.
   WinMM handles WAV decoding/output; actual device completion releases speech. */
static MCIDEVICEID speech_device;
static int audio_loop;
static unsigned silent_audio_ticks;
static unsigned char failed_tracks[112];
static void tutorial_audio_volume(void){
 if(speech_device&&!capture){MCI_DGV_SETAUDIO_PARMSA value={0};value.dwItem=MCI_DGV_SETAUDIO_VOLUME;value.dwValue=(DWORD)tr4_options.music*10;mciSendCommandA(speech_device,MCI_SETAUDIO,MCI_DGV_SETAUDIO_ITEM|MCI_DGV_SETAUDIO_VALUE,(DWORD_PTR)&value);}
}
static void tutorial_audio_stop(void){
 if(speech_device){mciSendCommandA(speech_device,MCI_CLOSE,MCI_WAIT,0);speech_device=0;}
 world.tutorial.active_track=-1;
 silent_audio_ticks=0;
}
/* Hidden tests use the original decoded WAV length without playing audio.
   Call once per simulation frame, including while a speech locks controls. */
static void tutorial_audio_silent_frame(void){
 if(silent_audio_ticks&&!--silent_audio_ticks&&!audio_loop){
  tutorial_audio_stop();
  if(!(world.cut&&world.cut->phase>=2)){
   world.tutorial.play_track=world.tutorial.ambient_track;
   world.tutorial.play_loop=1;
  }
 }
}
static void tutorial_audio_tick(void){
 Tr4GTutorial *t=&world.tutorial;
 int cut_playing=world.cut&&world.cut->phase>=2;
 if(t->stop_track){tutorial_audio_stop();t->stop_track=0;if(t->play_track<0&&!cut_playing){t->play_track=t->ambient_track;t->play_loop=1;}}
 if(t->play_track>=0){
  int track=t->play_track;audio_loop=t->play_loop;t->play_track=-1;tutorial_audio_stop();
  if(track<112&&!failed_tracks[track]){
   char relative[128];snprintf(relative,sizeof relative,"../assets/AUDIO/%s",world.audio_files[track]);
   MCI_OPEN_PARMSA open={0};open.lpstrDeviceType="mpegvideo";open.lpstrElementName=asset_path(relative);
   MCIERROR error=mciSendCommandA(0,MCI_OPEN,MCI_OPEN_TYPE|MCI_OPEN_ELEMENT|MCI_WAIT,(DWORD_PTR)&open);
   if(!error){
    speech_device=open.wDeviceID;
    tutorial_audio_volume();
    if(capture){
     MCI_STATUS_PARMS length={0};length.dwItem=MCI_STATUS_LENGTH;
     error=mciSendCommandA(speech_device,MCI_STATUS,MCI_STATUS_ITEM|MCI_WAIT,(DWORD_PTR)&length);
     if(!error)silent_audio_ticks=(unsigned)((length.dwReturn*30+999)/1000);
    }else {MCI_PLAY_PARMS play={0};error=mciSendCommandA(speech_device,MCI_PLAY,0,(DWORD_PTR)&play);}
   }
   if(error){failed_tracks[track]=1;char message[256]={0};mciGetErrorStringA(error,message,sizeof message);fprintf(stderr,"Tutorial track %d: %s\n",track,message);tutorial_audio_stop();}
   else t->active_track=track;
  }
 }
 if(speech_device&&!capture){MCI_STATUS_PARMS status={0};status.dwItem=MCI_STATUS_MODE;
  if(mciSendCommandA(speech_device,MCI_STATUS,MCI_STATUS_ITEM|MCI_WAIT,(DWORD_PTR)&status)||status.dwReturn!=MCI_MODE_PLAY){
   if(audio_loop){MCI_PLAY_PARMS play={0};play.dwFrom=0;if(mciSendCommandA(speech_device,MCI_PLAY,MCI_FROM,(DWORD_PTR)&play))tutorial_audio_stop();}
   else {tutorial_audio_stop();if(!cut_playing){t->play_track=t->ambient_track;t->play_loop=1;}}
  }
 }
}
