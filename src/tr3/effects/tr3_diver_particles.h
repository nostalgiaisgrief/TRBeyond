/* Owned underwater harpoon mist 42c670, shade argument 64. */
static void tr3_diver_mist(Tr3Spark *s,uint32_t *seed,int x,int y,int z,int sprite){
 memset(s,0,sizeof *s);
#define R() ((*seed=*seed*0x41c64e6du+12345), (int)((*seed>>10)&32767))
 s->on=1;s->dr=s->dg=s->db=128;s->fade=4+(R()&3);s->fade_black=12;
 s->life=s->start_life=20+(R()&3);s->blend=2;s->dynamic=255;
 s->x=x+(R()&15)-8;s->y=y+(R()&15)-8;s->z=z+(R()&15)-8;
 s->vx=(R()&255)-128;s->vy=-4-(R()&3);s->vz=(R()&255)-128;s->friction=4;
 s->flags=0x20a;if(R()&1){s->flags=0x21a;s->rotation=R()&4095;int negative=R()&1;int speed=16+(R()&15);s->rotation_speed=negative?-speed:speed;}
 s->scalar=3;s->sprite=(uint8_t)sprite;s->gravity=-4-(R()&3);s->max_y=-4-(R()&3);
 int size=32+(R()&7);s->dw=s->dh=size;s->sw=s->sh=s->width=s->height=size>>2;
#undef R
}
