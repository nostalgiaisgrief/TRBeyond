/* Lara movement and object sounds are animation commands in HOUSE.TR2. The level
   sample index selects a RIFF entry in MAIN.SFX. */
#include "tr3_sound_model.h"
typedef struct {SDL_AudioSpec format;Uint8 *pcm;Uint32 bytes;float *stereo;unsigned frames;} HomeSample;
static unsigned foot_seed;
typedef struct {HomeSample samples[16];unsigned count;int loaded;} HomeEffect;
typedef struct {SDL_AudioStream *stream;HomeSample *sample;unsigned cursor;
    int active,finished,detail,sound,loop,volume,gain_volume,pending,pitch,pan;float left,right;
} HomeVoice;
static HomeVoice home_voices[32];
static HomeEffect home_effects[370];
static int home_cue_seen;
static void clear_home_sound(void){
    home_cue_seen=0;
    for(unsigned i=0;i<32;i++)if(home_voices[i].stream)SDL_DestroyAudioStream(home_voices[i].stream);
    memset(home_voices,0,sizeof home_voices);
    for(unsigned i=0;i<370;i++){
        HomeEffect *e=home_effects+i;
        for(unsigned j=0;j<16;j++){SDL_free(e->samples[j].pcm);SDL_free(e->samples[j].stereo);}
    }
    memset(home_effects,0,sizeof home_effects);
}
static int load_home_effect(unsigned id){
    HomeEffect *e=home_effects+id;if(e->loaded)return e->count!=0;e->loaded=1;
    int detail=tr3_i16(level->sound_map+2*id);
    if((unsigned)detail>=level->sound_details.count)return 0;
    const uint8_t *d=level->sound_details.data+8*detail;
    unsigned first=tr3_u16(d),n=(tr3_u16(d+6)>>2)&15;
    if(!n || first+n>level->sample_indices.count)return 0;
    char path[MAX_PATH];if(!asset_path(path,"data/main.sfx"))return 0;
    FILE *f=fopen(path,"rb");if(!f)return 0;
    unsigned loaded=0;uint8_t header[12];
    for(unsigned i=0;loaded<n && fread(header,1,12,f)==12;i++){
        unsigned bytes=tr3_u32(header+4);
        if(memcmp(header,"RIFF",4) || memcmp(header+8,"WAVE",4) || bytes<4 || bytes>64*1024*1024)break;
        unsigned j=0;while(j<n && tr3_u32(level->sample_indices.data+4*(first+j))!=i)j++;
        if(j==n){if(fseek(f,(long)(bytes-4+(bytes&1)),SEEK_CUR))break;continue;}
        Uint8 *riff=malloc(bytes+8);if(!riff)break;memcpy(riff,header,12);
        int ok=fread(riff+12,1,bytes-4,f)==bytes-4 && SDL_LoadWAV_IO(SDL_IOFromConstMem(riff,bytes+8),true,
            &e->samples[j].format,&e->samples[j].pcm,&e->samples[j].bytes);
        free(riff);if(!ok)break;
        HomeSample *sample=e->samples+j;SDL_AudioSpec stereo={SDL_AUDIO_F32,2,sample->format.freq};
        Uint8 *converted=NULL;int length=0;
        if(!SDL_ConvertAudioSamples(&sample->format,sample->pcm,(int)sample->bytes,&stereo,&converted,&length))break;
        sample->stereo=(float *)converted;sample->frames=(unsigned)length/(2*sizeof(float));
        loaded++;if(bytes&1)fgetc(f);
    }
    fclose(f);if(loaded==n)e->count=n;
    return e->count!=0;
}
/* SDL holds the stream lock while invoking this callback. Only requested PCM
   is queued, so loop pan/pitch updates do not wait behind whole sample repeats. */
static void SDLCALL home_voice_pcm(void *user,SDL_AudioStream *stream,int additional,int total){
    (void)total;HomeVoice *v=user;if(!v->active || !v->sample || additional<=0)return;
    HomeSample *sample=v->sample;int needed=(additional+7)/8;float buffer[512*2];
    while(needed>0 && !v->finished){
        int count=needed<512?needed:512;
        if(!v->loop && (unsigned)count>sample->frames-v->cursor)count=(int)(sample->frames-v->cursor);
        for(int i=0;i<count;i++){
            buffer[i*2]=sample->stereo[v->cursor*2]*v->left;buffer[i*2+1]=sample->stereo[v->cursor*2+1]*v->right;
            if(++v->cursor==sample->frames){if(v->loop)v->cursor=0;else v->finished=1;}
        }
        if(count && !SDL_PutAudioStreamData(stream,buffer,count*8))break;
        if(v->finished)SDL_FlushAudioStream(stream);
        needed-=count;if(!count)break;
    }
}
static void home_voice_stop(HomeVoice *v){
    if(v->stream){SDL_LockAudioStream(v->stream);v->active=0;SDL_ClearAudioStream(v->stream);SDL_UnlockAudioStream(v->stream);}
    v->pending=0;
}
static int home_voice_alive(HomeVoice *v){
    if(!v->active)return 0;
    SDL_LockAudioStream(v->stream);
    int ended=v->finished && SDL_GetAudioStreamQueued(v->stream)==0 && SDL_GetAudioStreamAvailable(v->stream)==0;
    SDL_UnlockAudioStream(v->stream);
    if(ended)home_voice_stop(v);return v->active;
}
static void home_voice_parameters(HomeVoice *v){
    int pan=tr3_sound_pan(v->pan);
    v->left=pan>0?tr3_sound_gain(-pan):1.f;v->right=pan<0?tr3_sound_gain(pan):1.f;
    SDL_SetAudioStreamGain(v->stream,tr3_sound_gain(tr3_sound_decibels(v->gain_volume,tr3_effects_volume(sound_options.effects))));
    int rate=(int)(((int64_t)v->sample->format.freq*v->pitch)>>16);
    if(rate<100)rate=100;if(rate>100000)rate=100000;
    SDL_SetAudioStreamFrequencyRatio(v->stream,(float)rate/v->sample->format.freq);
}
static void home_sound_listener(int listener[3],int *angle){
    *angle=tr3_angle(home.target[2]-home.eye[2],home.target[0]-home.eye[0]);
    int perspective=(int)((visual_height?visual_height:480)/(2*tan(80*PI/360)*.75));
    listener[0]=home.eye[0]+((perspective*tr3_visual_sin(*angle))>>14);
    listener[1]=home.eye[1];listener[2]=home.eye[2]+((perspective*tr3_visual_sin(*angle+16384))>>14);
}
static void play_home_effect_flags(unsigned sound,int room,int x,int y,int z,unsigned caller_flags){
    if(!play_audio || (unsigned)room>=level->room_count)return;
    unsigned condition=sound&0xc000,id=sound&0x3fff;
    if(id>=370 || (condition && condition!=((level->rooms[room].flags&1)?0x8000u:0x4000u)))return;
    int detail=tr3_i16(level->sound_map+2*id);if((unsigned)detail>=level->sound_details.count)return;
    int position[]={x,y,z},listener[3],angle;home_sound_listener(listener,&angle);
    const uint8_t *d=level->sound_details.data+8*detail;Tr3SoundRequest request;
    int underwater=(unsigned)home.camera_room<level->room_count && (level->rooms[home.camera_room].flags&1);
    if(!tr3_sound_request(d,position,listener,angle,underwater,caller_flags,&foot_seed,&request))return;
    if(!load_home_effect(id))return;
    for(unsigned i=0;i<32;i++){
        HomeVoice *v=home_voices+i;if(!home_voice_alive(v) || v->detail!=detail)continue;
        if(request.mode==1)return;
        if(request.mode==2){home_voice_stop(v);break;}
        if(request.mode==3){
            if(request.volume>v->pending){v->pending=request.volume;v->pitch=request.pitch;v->pan=request.pan;}
            return;
        }
    }
    HomeVoice *v=NULL;
    for(unsigned i=0;i<32;i++)if(!home_voice_alive(home_voices+i)){v=home_voices+i;break;}
    if(!v){
        for(unsigned i=1;i<32;i++)if(!v || home_voices[i].volume<v->volume)v=home_voices+i;
        if(!v || request.volume<v->volume)return;home_voice_stop(v);
    }
    HomeEffect *e=home_effects+id;unsigned selected=(unsigned)(request.sample-tr3_i16(d));if(selected>=e->count)return;
    HomeSample *sample=e->samples+selected;if(!sample->frames)return;
    if(!audio_initialized)audio_initialized=SDL_InitSubSystem(SDL_INIT_AUDIO);
    if(!audio_initialized)return;
    SDL_AudioSpec format={SDL_AUDIO_F32,2,sample->format.freq};
    if(!v->stream)v->stream=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&format,home_voice_pcm,v);
    if(!v->stream)return;
    SDL_LockAudioStream(v->stream);SDL_ClearAudioStream(v->stream);SDL_SetAudioStreamFormat(v->stream,&format,NULL);
    v->sample=sample;v->cursor=0;v->active=1;v->finished=0;v->loop=request.mode==3;v->detail=detail;v->sound=(int)id;
    v->volume=v->gain_volume=v->pending=request.volume;v->pitch=request.pitch;v->pan=request.pan;home_voice_parameters(v);
    SDL_UnlockAudioStream(v->stream);SDL_ResumeAudioStreamDevice(v->stream);
}
static void play_home_effect(unsigned sound,int room,int x,int y,int z){play_home_effect_flags(sound,room,x,y,z,0);}
static void home_sound_finish_scene(void){
    for(unsigned i=0;i<32;i++){
        HomeVoice *v=home_voices+i;if(!home_voice_alive(v) || !v->loop)continue;
        if(!v->pending){home_voice_stop(v);continue;}
        SDL_LockAudioStream(v->stream);v->gain_volume=v->pending;home_voice_parameters(v);v->pending=0;v->volume=0;SDL_UnlockAudioStream(v->stream);
    }
}
static int load_movement_effects(void){
    unsigned char needed[370]={0};int loaded=0;foot_seed=0xd371f947u;
    for(unsigned id=0;id<309 && id<level->animations.count;id++){
        const uint8_t *a=level->animations.data+32*id;unsigned pos=tr3_u16(a+30);
        for(unsigned n=0;n<tr3_u16(a+28) && pos<level->commands.count;n++){
            unsigned op=tr3_u16(level->commands.data+2*pos++),words=op==1?3:(op==2 || op==5 || op==6)?2:0;
            if(pos+words>level->commands.count)return 0;
            if(op==5){unsigned sound=tr3_u16(level->commands.data+2*(pos+1))&0x3fff;if(sound<370)needed[sound]=1;}
            pos+=words;
        }
    }
    for(unsigned id=0;id<370;id++)if(needed[id] && tr3_i16(level->sound_map+2*id)>=0){
        if(!load_home_effect(id))return 0;loaded++;
    }
    return loaded;
}
static void home_audio_step(void){
    const Tr3HomeSound *events;int event_count=tr3_home_world_sounds(&home,&events);
    for(int i=0;i<event_count;i++){const Tr3HomeSound *e=events+i;play_home_effect_flags((unsigned)e->sound,e->room,e->x,e->y,e->z,e->flags);}
    if(home.switch_track && play_audio)play_wad(home.switch_track);
    for(int i=0;i<home.sound_count;i++)play_home_effect_flags((unsigned)home.sounds[i],home.room,home.x,home.y,home.z,home.sound_flags[i]);
    for(unsigned i=0;i<level->items.count;i++){
        const Tr3HomeItem *p=tr3_home_item(&home,i);
        if(p && p->active && p->visual_active && (p->object==330 || p->object==331))play_home_effect(150,p->room,p->x,p->y,p->z);
    }
    const Tr3Room *room=level->rooms+home.room;
    int x=(home.x-room->x)>>10,z=(home.z-room->z)>>10;
    if(!home_cue_seen && (unsigned)x<room->nx && (unsigned)z<room->nz){
        unsigned index=tr3_u16(room->sectors.data+8*(x*room->nz+z));
        if(index && index+3<=level->floors.count){
            const uint8_t *trigger=level->floors.data+index*2;
            if(tr3_u16(trigger)==0x8004 && tr3_u16(trigger+2)==0x3f00 && tr3_u16(trigger+4)==0xa065){
                home_cue_seen=1;if(play_audio)play_wad(101);
            }
        }
    }
    /* SoundEffects 42e200: Home has three placed ambience sources. Its
       unflipped map uses flag 128 (all three also carry the flipped flag). */
    for(unsigned i=0;i<level->sounds.count;i++){
        const uint8_t *p=level->sounds.data+16*i;
        if(tr3_u16(p+14)&128)play_home_effect(tr3_u16(p+12),home.room,tr3_i32(p),tr3_i32(p+4),tr3_i32(p+8));
    }
    home_sound_finish_scene();
}

static void home_sound_set_volume(void){
    for(unsigned i=0;i<32;i++){HomeVoice *v=home_voices+i;if(v->active){SDL_LockAudioStream(v->stream);home_voice_parameters(v);SDL_UnlockAudioStream(v->stream);}}
}
static void sound_options_save(void){
    if(!play_audio)return;
    char dir[MAX_PATH];snprintf(dir,sizeof dir,"%s",tr3_config_path);char *slash=strrchr(dir,'/');if(!slash)return;*slash=0;
    char *parent=strrchr(dir,'/');if(!parent)return;*parent=0;CreateDirectoryA(dir,NULL);*parent='/';CreateDirectoryA(dir,NULL);
    char value[16];snprintf(value,sizeof value,"%d",sound_options.music);WritePrivateProfileStringA("Sound","Music",value,tr3_config_path);
    snprintf(value,sizeof value,"%d",sound_options.effects);WritePrivateProfileStringA("Sound","Effects",value,tr3_config_path);
}
