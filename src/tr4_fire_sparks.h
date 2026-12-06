/* Guide / Lara fire: original 433d30, 433e10, 434770 and 435130.
   This pool contains world-space particles; it is separate from DrawFire's
   shared 20-particle template. */
_Static_assert(sizeof(Tr4GFireSpark)==52,"general spark layout");
static Tr4GFireSpark *fire_spark_allocate(Tr4GWorld *w){
 unsigned at=w->fire_spark_cursor,best=0;int life=4095;
 for(unsigned k=0;k<256;k++,at=(at+1)&255)if(!w->fire_sparks[at].active){best=at;goto found;}
 for(unsigned k=0;k<256;k++)if(w->fire_sparks[k].life<life){best=k;life=w->fire_sparks[k].life;}
found:w->fire_spark_cursor=(best+1)&255;Tr4GFireSpark *s=&w->fire_sparks[best];s->extras=0;s->dynamic=255;s->sprite=0;return s;
}
static int fire_draw_random(Tr4GWorld *w){w->fire_draw_random=w->fire_draw_random*0x41c64e6du+12345;return (w->fire_draw_random>>10)&32767;}
void tr4g_fire_spark(Tr4GWorld *w,const Tr4GPlayer *lara,int x,int y,int z,int type){
 if(!w->effects_enabled||abs(lara->x-x)>16384||abs(lara->z-z)>16384)return;
 Tr4GFireSpark *s=fire_spark_allocate(w);s->active=1;s->source[0]=255;s->source[1]=(uint8_t)((guide_random(w)&31)+48);s->source[2]=48;
 s->destination[0]=(uint8_t)((guide_random(w)&63)+192);s->destination[1]=(uint8_t)((guide_random(w)&63)+128);s->destination[2]=32;
 s->fade=(uint8_t)((guide_random(w)&3)+(type==255?5:20));s->black=(uint8_t)(type==255?6:8);s->life=s->life_start=(uint8_t)((guide_random(w)&(type==255?3:7))+(type==255?24:40));s->blend=2;
 int mask=type==255?63:type==1?31:15,half=(mask+1)/2;
 s->position[0]=x+(guide_random(w)&mask)-half;s->position[1]=y;s->position[2]=z+(guide_random(w)&mask)-half;
 s->velocity[0]=(int16_t)((guide_random(w)&255)-128);s->velocity[1]=(int16_t)(-16-(guide_random(w)&15));s->velocity[2]=(int16_t)((guide_random(w)&255)-128);s->friction=(uint8_t)(type==1?0x33:5);
 int rotated=guide_random(w)&1;s->flags=(uint16_t)(rotated?0x21a:0x20a);s->gravity=(int16_t)(-16-(guide_random(w)&31));s->max_y=(int8_t)(-16-(guide_random(w)&7));
 if(rotated){s->rotation=(int16_t)(guide_random(w)&4095);int negative=guide_random(w)&1;s->rotation_add=(int8_t)(negative?-16-(guide_random(w)&15):16+(guide_random(w)&15));}
 s->scalar=2;if(type==7)s->gravity=s->max_y=0;
 int size=(guide_random(w)&(type==255?15:31))+(type==255?48:type==1?64:32);s->size_start=s->size=(uint8_t)size;s->size_end=(uint8_t)(size>>4);
 if(type==7){s->fade>>=2;s->black>>=2;s->life_start>>=2;s->life=s->life_start;}
}
void tr4g_ignition_spark(Tr4GWorld *w,const Tr4GPlayer *lara,int x,int y,int z){
 if(!w->effects_enabled||abs(lara->x-x)>16384||abs(lara->z-z)>16384)return;
 int r=fire_draw_random(w);Tr4GFireSpark *s=fire_spark_allocate(w);s->active=1;memset(s->source,255,3);s->destination[0]=255;s->destination[1]=(uint8_t)((r&127)+64);s->destination[2]=(uint8_t)(192-s->destination[1]);
 s->life_start=s->life=10;s->fade=3;s->black=5;s->blend=2;s->friction=0x22;s->scalar=1;s->flags=2;
 s->position[0]=x+(r&7)-3;s->position[1]=y+((r>>3)&7)-3;s->position[2]=z+((r>>6)&7)-3;
 s->velocity[0]=(int16_t)(((r>>2)&255)-129);s->velocity[1]=(int16_t)(((r>>4)&255)-129);s->velocity[2]=(int16_t)(((r>>6)&255)-128);
 s->size=s->size_start=(uint8_t)(((r>>9)&3)+4);s->size_end=(uint8_t)(((r>>12)&1)+1);s->gravity=s->max_y=0;
 r=fire_draw_random(w);Tr4GFireSpark *t=fire_spark_allocate(w);t->active=1;for(int k=0;k<3;k++)t->source[k]=s->destination[k]>>1;memset(t->destination,32,3);t->black=4;t->blend=2;t->fade=(uint8_t)((r&3)+8);t->life=t->life_start=(uint8_t)(((r>>3)&7)+13);
 t->position[0]=x-1;t->position[1]=y-1;t->position[2]=z;t->velocity[0]=(int16_t)((r&63)-33);t->velocity[1]=-1;t->velocity[2]=(int16_t)(((r>>6)&63)-32);t->friction=4;
 t->flags=(uint16_t)((r&1)?0x21a:0x20a);if(r&1){t->rotation=(int16_t)(r>>3);t->rotation_add=(int8_t)((r&2)?-16-(r&15):16+(r&15));}
 t->gravity=(int16_t)(-8-((r>>3)&3));t->max_y=(int8_t)(-4-((r>>6)&3));t->scalar=2;t->size=t->size_start=(uint8_t)((((r>>8)&15)+24)>>3);t->size_end=(uint8_t)(((r>>8)&15)+24);
}
void tr4g_fire_sparks_tick(Tr4GWorld *w){
 for(int j=0;j<256;j++){
  Tr4GFireSpark *s=&w->fire_sparks[j];if(!s->active)continue;if(!--s->life){s->active=0;continue;}int age=s->life_start-s->life;
  if(age<s->fade){int t=(age<<16)/s->fade;for(int k=0;k<3;k++)s->color[k]=(uint8_t)(s->source[k]+(((s->destination[k]-s->source[k])*t)>>16));}
  else if(s->life<s->black){int t=((s->life-s->black)*65536)/s->black+65536;for(int k=0;k<3;k++)s->color[k]=(uint8_t)((s->destination[k]*t)>>16);if(s->color[0]<8&&s->color[1]<8&&s->color[2]<8){s->active=0;continue;}}
  else memcpy(s->color,s->destination,3);
  if(s->flags&16)s->rotation=(int16_t)((s->rotation+s->rotation_add)&4095);
  s->velocity[1]=(int16_t)(s->velocity[1]+s->gravity);if(s->max_y){int max=s->max_y*32;if(s->velocity[1]<max)s->velocity[1]=(int16_t)max;}
  int drag=s->friction&15;if(drag){s->velocity[0]=(int16_t)(s->velocity[0]-(s->velocity[0]>>drag));s->velocity[2]=(int16_t)(s->velocity[2]-(s->velocity[2]>>drag));}drag=s->friction>>4;if(drag)s->velocity[1]=(int16_t)(s->velocity[1]-(s->velocity[1]>>drag));
  for(int k=0;k<3;k++)s->position[k]+=s->velocity[k]>>5;s->size=(uint8_t)(s->size_start+(((s->size_end-s->size_start)*((age<<16)/s->life_start))>>16));
 }
}
