#ifndef TR3_STEAM_H
#define TR3_STEAM_H
/* Smoke emitter 42de80, Home's object 336 variant. */
static void tr3_steam_spark(Tr3Spark *s,Tr3Hair *rng,int x,int y,int z,int sprite){
    memset(s,0,sizeof *s);s->on=1;s->dr=s->dg=s->db=24;
    s->fade=(tr3_hair_random(rng)&7)+16;s->fade_black=64;
    s->life=s->start_life=(tr3_hair_random(rng)&15)+96;s->blend=2;s->dynamic=255;
    s->x=x+(tr3_hair_random(rng)&15)-8;s->y=y+(tr3_hair_random(rng)&15)-8;s->z=z+(tr3_hair_random(rng)&15)-8;
    s->vx=(tr3_hair_random(rng)&255)-128;s->vy=-16-(tr3_hair_random(rng)&15);s->vz=(tr3_hair_random(rng)&255)-128;s->friction=4;
    s->flags=0x30a;
    if(tr3_hair_random(rng)&1){s->flags=0x31a;s->rotation=tr3_hair_random(rng)&4095;int negative=tr3_hair_random(rng)&1;s->rotation_speed=(negative?-1:1)*(4+(tr3_hair_random(rng)&7));}
    s->scalar=3;s->sprite=(uint8_t)sprite;s->gravity=-8-(tr3_hair_random(rng)&7);s->max_y=-4-(tr3_hair_random(rng)&7);
    int size=(tr3_hair_random(rng)&31)+128;s->dw=(uint8_t)size;s->sw=s->width=(uint8_t)(size>>2);
    size+=(tr3_hair_random(rng)&31)+32;s->dh=(uint8_t)size;s->sh=s->height=(uint8_t)(size>>2);
    s->gravity>>=1;s->max_y>>=1;s->vy>>=1;
}
#endif
