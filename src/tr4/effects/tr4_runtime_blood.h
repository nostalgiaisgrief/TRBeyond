/* Guide impact: blood emitter 438f00 / update 438d90 (dry rooms). */
_Static_assert(sizeof(struct Tr4Blood)==36,"blood layout");
void tr4g_guide_blood(Tr4GWorld *w,Tr4GItem *i){
 if(!w->effects_enabled)return;int32_t bones[96];memcpy(bones,w->collision_models[37].bones,sizeof bones);bones[24]|=12;bones[80]|=12;
 int32_t point[3]={0,20,200};if(!tr4g_joint_point(w,&i->pose,bones,i->guide.joints,18,point))return;
 for(int n=0;n<8;n++){
  unsigned at=w->blood_cursor,best=at;int life=4095;
  for(int k=0;k<32;k++,at=(at+1)&31){struct Tr4Blood *b=&w->blood[at];if(!b->active){best=at;break;}if(b->life<life){life=b->life;best=at;}}
  w->blood_cursor=(best+1)&31;struct Tr4Blood *b=&w->blood[best];b->active=1;b->source=0;b->destination=(uint8_t)((guide_random(w)&63)+48);b->fade=4;b->black=8;b->life=b->life_start=(uint8_t)((guide_random(w)&7)+24);
  for(int k=0;k<3;k++)b->position[k]=point[k]+(guide_random(w)&31)-16;
  int angle=guide_random(w)&4095,speed=guide_random(w)&15;b->velocity[2]=(int16_t)((tr4g_cos(w,angle<<4)*speed)>>9);b->velocity[0]=(int16_t)((-tr4g_sin(w,angle<<4)*speed)>>9);
  b->velocity[1]=(int16_t)(-128-(guide_random(w)&255));b->friction=4;b->rotation=(int16_t)(guide_random(w)&4095);int negative=guide_random(w)&1;b->rotation_add=(int8_t)(negative?-64-(guide_random(w)&63):64+(guide_random(w)&63));
  b->gravity=(int16_t)((guide_random(w)&31)+31);b->size=b->size_start=(uint8_t)((guide_random(w)&7)+8);b->size_end=b->size>>2;
 }
}
void tr4g_blood_tick(Tr4GWorld *w){
 for(int j=0;j<32;j++){struct Tr4Blood *b=&w->blood[j];if(!b->active)continue;if(!--b->life){b->active=0;continue;}int age=b->life_start-b->life;
  if(age<b->fade)b->color=(uint8_t)(b->source+(((b->destination-b->source)*((age<<16)/b->fade))>>16));
  else if(b->life<b->black){b->color=(uint8_t)((b->destination*(((b->life-b->black)*65536)/b->black+65536))>>16);if(b->color<8){b->active=0;continue;}}
  else b->color=b->destination;
  b->rotation=(int16_t)((b->rotation+b->rotation_add)&4095);b->velocity[1]=(int16_t)(b->velocity[1]+b->gravity);
  b->velocity[0]=(int16_t)(b->velocity[0]-(b->velocity[0]>>4));b->velocity[2]=(int16_t)(b->velocity[2]-(b->velocity[2]>>4));
  for(int k=0;k<3;k++)b->position[k]+=b->velocity[k]>>5;b->size=(uint8_t)(b->size_start+(((b->size_end-b->size_start)*((age<<16)/b->life_start))>>16));
 }
}
