/* TriggerFlareSparks 42a8b0. The caller supplies the original hand/object
   emission point and direction; smoke is emitted after the fourth spark. */
static void tr3_flare_spark(Tr3Spark *s,Tr3Spark *smoke,Tr3Hair *rng,const int p[3],const int v[3],int sprite){
    memset(s,0,sizeof *s);s->on=1;s->sr=s->sg=s->sb=s->dr=255;s->dg=(tr3_hair_random(rng)&127)+64;s->db=192-s->dg;
    s->fade=3;s->fade_black=5;s->life=s->start_life=10;s->blend=2;s->dynamic=255;
    s->x=p[0]+(tr3_hair_random(rng)&7)-3;s->y=p[1]+(tr3_hair_random(rng)&7)-3;s->z=p[2]+(tr3_hair_random(rng)&7)-3;
    s->vx=(int16_t)(v[0]+(tr3_hair_random(rng)&255)-128);s->vy=(int16_t)(v[1]+(tr3_hair_random(rng)&255)-128);s->vz=(int16_t)(v[2]+(tr3_hair_random(rng)&255)-128);
    s->friction=0x22;s->scalar=1;s->sw=s->width=(tr3_hair_random(rng)&3)+4;s->dw=(tr3_hair_random(rng)&1)+1;s->sh=s->height=(tr3_hair_random(rng)&3)+4;s->dh=(tr3_hair_random(rng)&1)+1;s->flags=2;
    if(!smoke)return;
    Tr3Spark *t=smoke;memset(t,0,sizeof *t);t->on=1;t->sr=s->dr>>1;t->sg=s->dg>>1;t->sb=s->db>>1;t->dr=t->dg=t->db=32;
    t->fade=(tr3_hair_random(rng)&3)+8;t->fade_black=4;t->life=t->start_life=(tr3_hair_random(rng)&7)+13;t->blend=2;t->dynamic=255;
    t->x=p[0]+(v[0]>>5);t->y=p[1]+(v[1]>>5);t->z=p[2]+(v[2]>>5);t->vx=(int16_t)(v[0]+(tr3_hair_random(rng)&63)-32);t->vy=(int16_t)v[1];t->vz=(int16_t)(v[2]+(tr3_hair_random(rng)&63)-32);t->friction=4;t->flags=0x20a;
    if(tr3_hair_random(rng)&1){t->flags|=16;t->rotation=tr3_hair_random(rng)&4095;int negative=tr3_hair_random(rng)&1;t->rotation_speed=(int8_t)((negative?-1:1)*((tr3_hair_random(rng)&15)+16));}
    t->scalar=2;t->sprite=(uint8_t)sprite;t->gravity=-8-(tr3_hair_random(rng)&3);t->max_y=-4-(tr3_hair_random(rng)&3);
    int size=(tr3_hair_random(rng)&15)+24;t->dw=t->dh=(uint8_t)size;t->sw=t->sh=t->width=t->height=(uint8_t)(size>>3);
}
