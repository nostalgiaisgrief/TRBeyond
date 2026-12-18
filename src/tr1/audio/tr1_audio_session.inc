static void vr_sound_listener(double listener[3],int *room);
static int vr_sound_yaw(void);
/* DOS speech and secret fanfare belong to Music & Speech, not world SFX. */
static TombLevel *speech_level;
static TombSoundBank speech_bank;
static TombSoundMixer speech_effect_mixer;
static TombSoundOutput *speech_effect_output;
static int speech_level_number=-1,speech_source=-1;
static void speech_free(void){
 tomb_sound_output_close(speech_effect_output);speech_effect_output=NULL;
 tomb_sound_bank_free(&speech_bank);tomb_level_free(speech_level);speech_level=NULL;
 speech_level_number=speech_source=-1;
}
static TombSoundBank *speech_samples(void){
 if(custom_campaign_id || level_number>=UB_FIRST_LEVEL || music_source()==source_selected)return &sound_bank;
 if(speech_level_number!=level_number || speech_source!=music_source()){
  speech_free();speech_level_number=level_number;speech_source=music_source();
  char path[MAX_PATH],relative[80],error[128];
  snprintf(relative,sizeof relative,"DATA/%s",level_choices[level_number].file);
  size_t n=strlen(relative);
  if(!(source_legacy && music_source()==1) && n>4)memcpy(relative+n-4,".TBL",5);
  source_path_for(path,relative,music_source());
  speech_level=tomb_level_load(path,error,sizeof error);
  if(speech_level && tomb_sound_bank_load(&speech_bank,speech_level)){
   speech_bank.source_count=0; /* Never duplicate the other edition's ambient effects. */
   tomb_sound_init(&speech_effect_mixer,&speech_bank);
   speech_effect_output=tomb_sound_output_open(&speech_effect_mixer);
  }
 }
 return &speech_bank;
}
static void sound_tick(void) {
    double listener[3]={play.lara.actor.x,play.lara.actor.y-450,play.lara.actor.z};
    int room=play.lara.actor.room;
    if(play.shooter.mode==TOMB_MODE_VR)vr_sound_listener(listener,&room);
    if(play.shooter.mode==TOMB_MODE_SHOOTER || play.shooter.mode==TOMB_MODE_FPS)room=tomb_shooter_listener(&play,listener);
    else if(camera.ready && play.shooter.mode!=TOMB_MODE_VR){
        memcpy(listener,camera.target,sizeof listener);room=camera.room;
    }
    int wet=room>=0 && (size_t)room<level->room_count && (level->rooms[room].flags&1);
    double origin[3]={play.lara.actor.x,play.lara.actor.y,play.lara.actor.z};
    int yaw=play.lara.actor.yaw+play.lara.head_yaw+play.lara.torso_yaw;
    if(play.shooter.mode==TOMB_MODE_SHOOTER || play.shooter.mode==TOMB_MODE_FPS){memcpy(origin,listener,sizeof origin);yaw=play.shooter.yaw;}
    else if(play.shooter.mode==TOMB_MODE_VR){memcpy(origin,listener,sizeof origin);yaw=vr_sound_yaw();}
    TombSoundEvent effects[TOMB_SOUND_EVENTS],secrets[TOMB_SOUND_EVENTS];size_t ne=0,ns=0;
    for(size_t i=0;i<play.sound_count;i++){
      if(music_source()!=0 && music_selected!=source_selected && play.sounds[i].kind==5 && play.sounds[i].id==173)secrets[ns++]=play.sounds[i];
      else effects[ne++]=play.sounds[i];
    }
    if(coop_connected){
        for(unsigned j=0;j<partner.sound_count && ne<TOMB_SOUND_EVENTS;j++){
            TombSoundEvent event=partner.sounds[j];
            if(event.kind==5 && event.id!=173)effects[ne++]=event;
        }
    }
    if(ns)speech_samples();
    tomb_sound_output_spatial_frame(sound_output,effects,ne,objects.peru && objects.peru->flipped,wet,listener,origin,yaw);
    if(speech_effect_output)tomb_sound_output_spatial_frame(speech_effect_output,secrets,ns,0,wet,listener,origin,yaw);
}

static TombSoundOutput *music_output;
static TombMusic music_mixer;
static unsigned char *music_data;
#include "music_ps1.h"
static unsigned playing_music_serial;
static TombPS1Music ps1_music;
static int requested_music_track;
static int combined_background;
static double combined_background_gain;
static void audio_close_stream(void) {
    tomb_sound_output_close(music_output);music_output=NULL;free(music_data);music_data=NULL;audio_error[0]=0;
}
static void audio_stop(void) {
    audio_close_stream();speech_free();playing_track=0;playing_music_serial=0;requested_music_track=0;
    ps1_music=(TombPS1Music){0};audio_paused=0;combined_background=0;combined_background_gain=0;
}
static void audio_start_track(int track,int gain) {
    unsigned char *next_data=NULL;TombSoundSample next_sample={0};int loop=0,ready=0;
    playing_track=track;audio_error[0]=0;
    int source_selection=combined_background?1:music_source();
        if(track) {
            int source=source_selection==0?(track>=2 && track<=57?track:0):tomb_music_source(track);
            loop=source_selection==0?title_mode:source>0;
            /* DOS 38cf7 requests sound ID track+148 from the current level. */
            if(source==-3){
                TombSoundBank *bank=speech_samples();
                int detail=bank->map[track+148];
                if(bank->details && detail>=0 && (size_t)detail<bank->detail_count){
                    unsigned sample=bank->details[detail].sample;
                    if(sample<bank->sample_count){next_sample=bank->samples[sample];ready=1;}
                }
            }else{
                char file[MAX_PATH],relative[80];
                snprintf(relative,sizeof relative,"AUDIO/%s%02d.wav",source>0?"cd":"track",source>0?source:track);source_path_for(file,relative,source_selection);
                FILE *f=fopen(file,"rb");long bytes=0;
                if(f){if(!fseek(f,0,SEEK_END))bytes=ftell(f);rewind(f);if(bytes>0 && bytes<100000000)next_data=malloc((size_t)bytes);if(next_data && fread(next_data,1,(size_t)bytes,f)!=(size_t)bytes){free(next_data);next_data=NULL;}fclose(f);}
                ready=next_data && tomb_sound_sample(&next_sample,next_data,(size_t)bytes);
            }
        }
    if(!ready)next_sample=(TombSoundSample){0};
    if(!music_output){
        music_mixer=(TombMusic){0};
        music_output=music_stream_open(&music_mixer,0);
    }
    if(music_output)tomb_sound_output_track(music_output,&next_sample,loop,gain,settings_music);
    else music_mixer.sample=(TombSoundSample){0};
    free(music_data);music_data=next_data;
    if(track && (!ready || !music_output))snprintf(audio_error,sizeof audio_error,"Music track %d unavailable",track);
}
static void audio_update(int suspended,double dt) {
    int track=title_mode?2:caves?objects.progress->music.current_track:play.gym.current_track;
    unsigned serial=title_mode?0:caves?objects.progress->music.audio_serial:play.gym.audio_serial;
    if(music_selected==3 && !title_mode){
        if(track<2 || track>57)track=0;
        int changed=track!=requested_music_track || serial!=playing_music_serial;
        if(changed){
            requested_music_track=track;playing_music_serial=serial;
            combined_background=0;combined_background_gain=0;
            /* A trigger starts immediately: no PS1 fade-out wait. */
            audio_start_track(track,32767);
        }
        int finished=!music_output || !music_mixer.sample.rate || (!combined_background &&
            (uint64_t)tomb_sound_output_track_samples(music_output)*music_mixer.sample.rate >=
            (uint64_t)music_mixer.sample.frames*TOMB_SOUND_RATE);
        if(finished && !combined_background){
            combined_background=1;combined_background_gain=0;
            audio_start_track(tomb_music_level_track(level_number),0);
        }
        if(combined_background){
            if(!suspended)combined_background_gain=fmin(1.0,combined_background_gain+dt);
            tomb_sound_output_gain(music_output,(int)(32767*combined_background_gain));
        }
    }else if(music_source()==0){
        if(track<2 || track>57)track=0;
        /* Use the device playback position, not the mixer position (which is
           several buffers ahead), to recognize a completed one-shot. */
        if(!title_mode && ps1_music.active && music_output && music_mixer.sample.rate &&
           (uint64_t)tomb_sound_output_track_samples(music_output)*music_mixer.sample.rate >=
           (uint64_t)music_mixer.sample.frames*TOMB_SOUND_RATE)tomb_ps1_music_finished(&ps1_music);
        if(track!=requested_music_track || serial!=playing_music_serial){
            tomb_ps1_music_request(&ps1_music,track);
            requested_music_track=track;playing_music_serial=serial;
        }
        if(title_mode || !suspended){
            /* The USA executable installs its CD update in the vertical-blank
               callback (0x80053b04), independent of the 30 Hz game simulation. */
            ps1_music.clock+=dt*60.0;
            while(ps1_music.clock>=1.0){
                ps1_music.clock-=1.0;
                if(tomb_ps1_music_tick(&ps1_music))audio_start_track(ps1_music.active,0);
            }
        }
        tomb_sound_output_gain(music_output,ps1_music.gain*32767/129);
    }else if(track!=playing_track){
        audio_start_track(track,32767);playing_music_serial=serial;
    }
    tomb_sound_output_volume(music_output,settings_music);
    if(music_output)tomb_sound_output_update(music_output,(title_mode?0:suspended) || (music_selected==0 && ps1_music.stopped));
    tomb_sound_output_volume(speech_effect_output,settings_sound);tomb_sound_output_update(speech_effect_output,suspended);
    tomb_sound_output_volume(sound_output,settings_sound);tomb_sound_output_volume(ring_sound_output,settings_sound);
}
