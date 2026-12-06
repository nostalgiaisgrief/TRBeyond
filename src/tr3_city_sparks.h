/* Owned electric-fence spark 40f080. City uses the harmless ambient branch. */
static void tr3_city_spark(Tr3Spark *s,uint32_t *seed,int x,int y,int z,int lethal){
 memset(s,0,sizeof *s);
#define R() tr3_nav_random(seed)
 s->on=1;s->sr=s->sg=s->sb=(R()&63)+192;s->db=(R()&63)+192;s->dr=s->sb>>2;s->dg=s->sb>>1;
 s->fade=8;s->fade_black=16;s->life=s->start_life=(R()&7)+32;s->blend=2;s->dynamic=255;
 s->x=x;s->y=y;s->z=z;s->vx=2*(R()&255)-256;s->vy=(R()&15)-32*lethal-8;s->vz=2*(R()&255)-256;
 s->friction=4;s->flags=2;s->scalar=lethal+1;s->sw=s->dw=s->dh=1;s->width=s->height=s->sh=(R()&3)+4;s->gravity=(R()&15)+16;
#undef R
}
