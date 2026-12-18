/* Owned green mist emitter 423efa..42405d. */
static void tr3_luds_mist(Tr3Spark *s,uint32_t *seed,int x,int y,int z,int sprite){
 memset(s,0,sizeof *s);
#define R() ((*seed=*seed*0x41c64e6du+12345), (int)((*seed>>10)&32767))
 s->on=1;s->dr=12;s->dg=32;s->fade=24+(R()&7);s->fade_black=32;
 s->life=s->start_life=64+(R()&7);s->blend=2;s->dynamic=255;
 s->x=x+(R()&511)-256;s->y=y-(R()&15)-264;s->z=z+(R()&1023)-512;
 s->vx=(R()&255)-128;s->vy=-1-(R()&1);s->vz=(R()&255)-128;s->friction=4;
 s->flags=0x20a;if(R()&1){s->flags=0x21a;s->rotation=R()&4095;int negative=R()&1;int speed=4+(R()&7);s->rotation_speed=negative?-speed:speed;}
 s->scalar=3;s->sprite=(uint8_t)sprite;int size=96+(R()&31);
 s->width=s->sw=s->dw=size>>1;s->height=s->sh=s->dh=(size+(R()&31)+32)>>1;
#undef R
}
