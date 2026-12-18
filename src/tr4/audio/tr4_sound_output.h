/* Native DirectSound output. Original API operations: 473970, 4733b0,
   473400 and 473a50. No code from the original executable is executed. */
static LPDIRECTSOUND sound_device;
static LPDIRECTSOUNDBUFFER sound_samples[1024],sound_channels[32];
static Tr4GSoundVoice sound_voices[32];
static Tr4GSoundInfo sound_info[370];
static Tr4GSoundEmitter *sound_emitters;static unsigned sound_emitter_count;
static int16_t sound_map[370];
static uint32_t sound_count,sound_info_count,sound_draw_seed=0xd371f947;
static int32_t sound_camera[3];static int sound_camera_angle,sound_water;
static unsigned sound_script_options;
static int sound_setting=80;
static void sound_quality(void){
 if(!sound_device)return;static const DWORD rates[]={11025,22050,44100};
 LPDIRECTSOUNDBUFFER primary=NULL;DSBUFFERDESC desc={0};desc.dwSize=sizeof desc;desc.dwFlags=DSBCAPS_PRIMARYBUFFER;
 if(SUCCEEDED(IDirectSound_CreateSoundBuffer(sound_device,&desc,&primary,NULL))){DWORD rate=rates[tr4_options.quality];WAVEFORMATEX format={WAVE_FORMAT_PCM,2,rate,rate*4,4,16,0};IDirectSoundBuffer_SetFormat(primary,&format);IDirectSoundBuffer_Release(primary);}
}
static void sound_stop(void *unused,int slot){
 (void)unused;if(slot<0||slot>=32)return;
 if(sound_channels[slot]){IDirectSoundBuffer_Stop(sound_channels[slot]);IDirectSoundBuffer_Release(sound_channels[slot]);sound_channels[slot]=NULL;}
}
static int sound_playing(void *unused,int slot){
 (void)unused;DWORD status=0;if(!sound_channels[slot])return 0;
 if(FAILED(IDirectSoundBuffer_GetStatus(sound_channels[slot],&status))||!(status&DSBSTATUS_PLAYING)){sound_stop(NULL,slot);return 0;}return 1;
}
static LONG sound_volume(int volume){
 return tr4g_sound_volume(volume,sound_setting); /* Root's initial SFX volume at 4b38b0 is 80. */
}
static void sound_update(void *unused,int slot,int volume,int pan,int pitch){
 (void)unused;LPDIRECTSOUNDBUFFER b=sound_channels[slot];if(!b)return;
 IDirectSoundBuffer_SetVolume(b,sound_volume(volume));
 IDirectSoundBuffer_SetPan(b,tr4g_sound_pan(pan));
 if(pitch!=-1)IDirectSoundBuffer_SetFrequency(b,tr4g_sound_frequency(pitch));
}
static int sound_play(void *unused,const Tr4GSoundParameters *p,int loop){
 (void)unused;if(p->sample<0||(unsigned)p->sample>=sound_count||!sound_samples[p->sample])return -2;
 int slot;for(slot=0;slot<32;slot++)if(!sound_playing(NULL,slot))break;if(slot==32)return -1;
 LPDIRECTSOUNDBUFFER b=NULL;if(FAILED(IDirectSound_DuplicateSoundBuffer(sound_device,sound_samples[p->sample],&b)))return -1;
 sound_channels[slot]=b;sound_update(NULL,slot,p->volume,(int16_t)p->pan,p->pitch);IDirectSoundBuffer_SetCurrentPosition(b,0);
 if(FAILED(IDirectSoundBuffer_Play(b,0,0,loop?DSBPLAY_LOOPING:0))){sound_stop(NULL,slot);return -1;}return slot;
}
static Tr4GSoundBackend sound_backend={NULL,sound_play,sound_playing,sound_stop,sound_update};
static void sound_silence(void){for(int j=0;j<32;j++){sound_stop(NULL,j);sound_voices[j].info=-1;}}
static void sound_reset(void){sound_silence();sound_draw_seed=0xd371f947;} /* 45f0a0 */
static void sound_unload(void){
 sound_silence();for(unsigned j=0;j<sound_count;j++)if(sound_samples[j]){IDirectSoundBuffer_Release(sound_samples[j]);sound_samples[j]=NULL;}
 sound_count=0;free(sound_emitters);sound_emitters=NULL;sound_emitter_count=0;if(sound_device){IDirectSound_Release(sound_device);sound_device=NULL;}world.sound_event=NULL;
}
static void sound_event(void *unused,int id,const int32_t *position,unsigned flags){
 (void)unused;if(!sound_device||id<0||id>=370)return;
 if(!(flags&2)&&(int)(flags&1)!=sound_water)return;
 if(id==2){unsigned variant=(sound_script_options>>4)&7;if(variant==1)id=348;else if(variant==6)id=349;}
 int index=sound_map[id];if(index<0||(unsigned)index>=sound_info_count)return;
 Tr4GSoundParameters p;if(tr4g_sound_parameters(&world,&sound_info[index],&sound_draw_seed,position,sound_camera,sound_camera_angle,flags,&p))tr4g_sound_voice(sound_voices,&sound_info[index],index,&p,position,&sound_backend);
}
static void sound_load(void){
 sound_setting=tr4_options.sfx;
 FILE *script=fopen(asset_path("../assets/SCRIPT.DAT"),"rb");if(!script)fail("Missing original SCRIPT.DAT");read_exact(script,&sound_script_options,4);fclose(script);
 sound_unload();sound_reset();FILE *f=fopen(level_asset_path("sounds.bv4"),"rb");if(!f)fail("Missing sound cache. Run build.ps1.");char header[36];read_exact(f,header,sizeof header);if(memcmp(header,"SN41",4))fail("Invalid sound cache");
 uint32_t n;read_exact(f,&n,4);if(n!=sizeof sound_map)fail("Invalid sound map");read_exact(f,sound_map,n);
 read_exact(f,&n,4);if(n%8||n>sizeof sound_info)fail("Invalid sound info");sound_info_count=n/8;read_exact(f,sound_info,n);
 read_exact(f,&n,4);if(n%16||n>1000000)fail("Invalid sound emitter data");sound_emitters=allocate(n);sound_emitter_count=n/16;read_exact(f,sound_emitters,n);
 read_exact(f,&n,4);if(n%4||n>1000000||fseek(f,n,SEEK_CUR))fail("Invalid sound sample indices");
 read_exact(f,&sound_count,4);if(sound_count>1024)fail("Invalid sample count");
 if(!capture){HRESULT hr=DirectSoundCreate(NULL,&sound_device,NULL);if(SUCCEEDED(hr))hr=IDirectSound_SetCooperativeLevel(sound_device,window,DSSCL_PRIORITY);if(FAILED(hr)){fprintf(stderr,"Sound output unavailable (0x%08lx)\n",(unsigned long)hr);if(sound_device)IDirectSound_Release(sound_device);sound_device=NULL;}sound_quality();}
 WAVEFORMATEX format={WAVE_FORMAT_PCM,1,22050,44100,2,16,0};
 for(unsigned j=0;j<sound_count;j++){
  read_exact(f,&n,4);if(n>0x40000)fail("Invalid sample size");void *pcm=allocate(n);read_exact(f,pcm,n);
  if(sound_device&&n){DSBUFFERDESC desc={0};desc.dwSize=sizeof desc;desc.dwFlags=DSBCAPS_CTRLVOLUME|DSBCAPS_CTRLPAN|DSBCAPS_CTRLFREQUENCY|DSBCAPS_STATIC;desc.dwBufferBytes=n;desc.lpwfxFormat=&format;
   HRESULT hr=IDirectSound_CreateSoundBuffer(sound_device,&desc,&sound_samples[j],NULL);
   if(SUCCEEDED(hr)){void *a,*b;DWORD na,nb;hr=IDirectSoundBuffer_Lock(sound_samples[j],0,n,&a,&na,&b,&nb,0);if(SUCCEEDED(hr)){memcpy(a,pcm,na);if(nb)memcpy(b,(char *)pcm+na,nb);IDirectSoundBuffer_Unlock(sound_samples[j],a,na,b,nb);}}
   if(FAILED(hr)){fprintf(stderr,"Cannot prepare sound sample %u (0x%08lx)\n",j,(unsigned long)hr);if(sound_samples[j])IDirectSoundBuffer_Release(sound_samples[j]);sound_samples[j]=NULL;}
  }free(pcm);
 }
 if(fgetc(f)!=EOF)fail("Unexpected sound cache data");fclose(f);world.sound_event=sound_event;
}
static void sound_begin(void){
 world.sound_event=sound_event;world.sound_context=NULL;
 if(chase.initialized){sound_camera[0]=chase.position.x;sound_camera[1]=chase.position.y;sound_camera[2]=chase.position.z;sound_camera_angle=tr4g_sound_listener_angle(&world,chase.target.x-chase.position.x,chase.target.z-chase.position.z);int room=chase.position.room;sound_water=room>=0&&(unsigned)room<world.nr?(world.rooms[room].flags&1):0;return;}
 sound_camera[0]=(int32_t)(camera[0]*1024);sound_camera[1]=(int32_t)(-camera[1]*1024);sound_camera[2]=(int32_t)(camera[2]*1024);
 sound_camera_angle=(int)(-yaw*(4096/(2*PI)));sound_water=current>=0&&(unsigned)current<world.nr?(world.rooms[current].flags&1):0;
}
static void sound_end(void){sound_begin();if(sound_device){tr4g_sound_emitters(&world,sound_emitters,sound_emitter_count);tr4g_sound_end_frame(&world,sound_voices,sound_info,sound_camera,sound_camera_angle,&sound_backend);}}
