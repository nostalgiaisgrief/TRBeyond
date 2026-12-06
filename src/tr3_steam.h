#ifndef TR3_STEAM_H
#define TR3_STEAM_H
/* Owned SmokeEmitterControl 42de80: black smoke 335 and steam 336. */
static void tr3_smoke_emitter_spark(Tr3Spark *s,Tr3Hair *rng,int x,int y,int z,int sprite,int object){
    memset(s,0,sizeof *s);s->on=1;s->dr=s->dg=s->db=object==335?32:24;
    s->fade=(tr3_hair_random(rng)&7)+16;s->fade_black=64;
    s->life=s->start_life=(tr3_hair_random(rng)&15)+96;s->blend=object==335?3:2;s->dynamic=255;
    s->x=x+(tr3_hair_random(rng)&15)-8;s->y=y+(tr3_hair_random(rng)&15)-8;s->z=z+(tr3_hair_random(rng)&15)-8;
    s->vx=(tr3_hair_random(rng)&255)-128;s->vy=-16-(tr3_hair_random(rng)&15);s->vz=(tr3_hair_random(rng)&255)-128;s->friction=4;
    s->flags=0x30a;
    if(tr3_hair_random(rng)&1){s->flags=0x31a;s->rotation=tr3_hair_random(rng)&4095;int negative=tr3_hair_random(rng)&1;s->rotation_speed=(negative?-1:1)*(4+(tr3_hair_random(rng)&7));}
    s->scalar=3;s->sprite=(uint8_t)sprite;s->gravity=-8-(tr3_hair_random(rng)&7);s->max_y=-4-(tr3_hair_random(rng)&7);
    int size=(tr3_hair_random(rng)&31)+128;s->dw=(uint8_t)size;s->sw=s->width=(uint8_t)(size>>2);
    size+=(tr3_hair_random(rng)&31)+32;s->dh=(uint8_t)size;s->sh=s->height=(uint8_t)(size>>2);
    if(object==336){s->gravity>>=1;s->max_y>>=1;s->vy>>=1;}
}
#endif
