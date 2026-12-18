/* SoundEffect 45f2af..45f4cb: parameter preparation, before voice policy.
   Draw RNG 490f00 is independent of the gameplay/control RNG. */
static int sound_random(uint32_t *seed){*seed=*seed*UINT32_C(0x41c64e6d)+0x3039;return (*seed>>10)&32767;}
int tr4g_sound_volume(int volume,int setting){ /* 473a50 */
 int db=8000-(int)((double)(32767-volume)*0.30518510937690735);db=clamp(db,-10000,0);return clamp(db+(setting-100)*50,-10000,0);
}
int tr4g_sound_pan(int pan){pan=(int16_t)pan;if(pan< -16384)pan=-32768-pan;else if(pan>16384)pan=32768-pan;return pan>>4;}
unsigned tr4g_sound_frequency(int pitch){uint32_t f=(uint32_t)(int64_t)((double)pitch/65536*22050);return f<100?100:f>100000?100000:f;}
int tr4g_sound_listener_angle(const Tr4GWorld *w,int dx,int dz){return target_angle(w,dz,dx)>>4;} /* 449a69 / 48fd40 */
void tr4g_sound_emit(const Tr4GWorld *w,int id,const Tr4GPlayer *source,unsigned flags){
 if(w->sound_event){int32_t position[3]={0};if(source){position[0]=source->x;position[1]=source->y;position[2]=source->z;}w->sound_event(w->sound_context,id,source?position:NULL,flags);}
}
void tr4g_sound_emitters(const Tr4GWorld *w,const Tr4GSoundEmitter *emitters,unsigned count){ /* 4370e0 */
 if(!w->sound_event)return;
 for(unsigned j=0;j<count;j++)if(emitters[j].flags&(w->flip_status?0x40:0x80))w->sound_event(w->sound_context,emitters[j].sound,emitters[j].position,0);
}
int tr4g_sound_parameters(const Tr4GWorld *w,const Tr4GSoundInfo *info,uint32_t *seed,const int32_t *position,const int32_t camera[3],int camera_angle,uint32_t flags,Tr4GSoundParameters *out){
 memset(out,0,sizeof *out);
 if(info->chance&&(sound_random(seed)&255)>info->chance)return 0;
 int radius=(info->radius+1)*1024,distance=0,pan=0;
 if(position){
  int dx=position[0]-camera[0],dy=position[1]-camera[1],dz=position[2]-camera[2];
  if(dx< -radius||dx>radius||dy< -radius||dy>radius||dz< -radius||dz>radius)return 0;
  uint32_t sq=(uint32_t)dx*dx+(uint32_t)dy*dy+(uint32_t)dz*dz;
  if(sq>(uint32_t)radius*radius)return 0;
  if(sq>=1048576)distance=rope_sqrt((int32_t)sq)-1024;
  if(!(info->flags&0x1000))pan=-target_angle(w,dz,dx)+camera_angle*16;
 }
 int base=info->volume*64;if(info->flags&0x4000)base-=sound_random(seed)>>3;
 int volume=base;
 if(distance){uint32_t angle=((uint32_t)distance<<14)/(unsigned)radius;volume=mul_shift(4096-tr4g_sin(w,angle)/4,volume,12);}
 if(volume<=0)return 0;if(volume>32767)volume=32767;
 int pitch=(flags&4)?(int)(flags>>8):65536;pitch+=info->pitch*512;
 if(info->flags&0x2000)pitch+=(sound_random(seed)*6000>>14)-6000;
 if(info->sample<0)return 0;
 int count=(info->flags>>2)&15,sample=info->sample;if(count!=1)sample+=sound_random(seed)*count>>15;
 *out=(Tr4GSoundParameters){base,volume,(uint16_t)pan,pitch,distance,sample};return 1;
}
static void sound_store(Tr4GSoundVoice *v,int index,const Tr4GSoundParameters *p,const int32_t *position){
 *v=(Tr4GSoundVoice){p->base,p->volume,p->pan,p->pitch,index,p->distance,{0,0,0}};if(position)memcpy(v->position,position,12);
}
int tr4g_sound_voice(Tr4GSoundVoice voices[32],Tr4GSoundInfo *info,int index,const Tr4GSoundParameters *p,const int32_t *position,const Tr4GSoundBackend *b){ /* 45f4cb..45f7c8 */
 int mode=info->flags&3;
 if(mode)for(int j=0;j<32;j++)if(voices[j].info==index){
  if(mode==3){if(p->volume<=voices[j].volume)return 0;sound_store(&voices[j],index,p,position);return 1;}
  if(mode==2){b->stop(b->context,j);voices[j].info=-1;break;}
  if(b->playing(b->context,j))return 0;voices[j].info=-1;
 }
 int slot=b->play(b->context,p,mode==3);
 if(slot<0){
  if(slot!=-1){info->sample=-1;return 0;}
  int quiet=0x8000000,victim=-1;
  for(int j=1;j<32;j++)if(voices[j].info>=0&&voices[j].volume<=quiet){quiet=voices[j].volume;victim=j;}
  if(p->volume<quiet||victim<0)return 0;
  b->stop(b->context,victim);voices[victim].info=-1;
  slot=b->play(b->context,p,mode==3);
  if(slot<0)return 0;sound_store(&voices[slot],index,p,position);return 1;
 }
 sound_store(&voices[slot],index,p,position);return 1;
}
static void sound_reposition(const Tr4GWorld *w,Tr4GSoundVoice *v,const Tr4GSoundInfo *info,const int32_t camera[3],int angle){ /* 45f7f0 */
 if(!v->distance&&!v->position[0]&&!v->position[1]&&!v->position[2])return;
 int radius=info->radius*1024,dx=v->position[0]-camera[0],dy=v->position[1]-camera[1],dz=v->position[2]-camera[2];
 uint32_t sq=(uint32_t)dx*dx+(uint32_t)dy*dy+(uint32_t)dz*dz;
 if(dx< -radius||dx>radius||dy< -radius||dy>radius||dz< -radius||dz>radius||sq>(uint32_t)radius*radius){v->distance=v->pan=v->volume=0;return;}
 int distance=sq<1048576?0:rope_sqrt((int32_t)sq)-1024,volume=v->base;
 if(distance){uint32_t a=((uint32_t)distance<<14)/(unsigned)radius;volume=mul_shift(4096-tr4g_sin(w,a)/4,volume,12);}
 if(volume<=0){v->distance=v->pan=v->volume=0;return;}
 v->volume=volume>32767?32767:volume;v->pan=(uint16_t)(-target_angle(w,dz,dx)+angle*16);v->distance=distance;
}
void tr4g_sound_end_frame(const Tr4GWorld *w,Tr4GSoundVoice voices[32],const Tr4GSoundInfo *info,const int32_t camera[3],int camera_angle,const Tr4GSoundBackend *b){ /* 45f960 */
 for(int j=0;j<32;j++){Tr4GSoundVoice *v=&voices[j];if(v->info<0)continue;
  if((info[v->info].flags&3)==3){
   if(v->volume){b->update(b->context,j,v->volume,(int16_t)v->pan,v->pitch);v->volume=0;}
   else{b->stop(b->context,j);v->info=-1;}
  }else if(!b->playing(b->context,j))v->info=-1;
  else{sound_reposition(w,v,&info[v->info],camera,camera_angle);b->update(b->context,j,v->volume,(int16_t)v->pan,-1);}
 }
}
