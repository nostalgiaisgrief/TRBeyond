/* TriggerKayakMist 43bdf0, dry hull contact particles. */
static void tr3_kayak_mist(Tr3Spark *s,uint32_t *seed,const int point[3],int sprite){
 memset(s,0,sizeof *s);
#define R() tr3_nav_random(seed)
 s->on=1;s->sr=s->sg=s->sb=128;s->dr=s->dg=s->db=192;s->fade=2;s->fade_black=4;s->life=s->start_life=(R()&3)+6;s->blend=2;s->dynamic=255;
 s->x=point[0]+(R()&15)-8;s->y=point[1]+(R()&15)-8;s->z=point[2]+(R()&15)-8;s->vx=(R()&255)-128;s->vz=(R()&255)-128;s->vy=(R()&255)-128;s->friction=3;
 s->flags=0x20a;if(R()&1){s->flags=0x21a;s->rotation=R()&4095;int negative=R()&1,amount=(R()&15)+16;s->rotation_speed=negative?-amount:amount;}
 s->scalar=4;s->sprite=sprite;s->dw=s->dh=(R()&7)+16;s->sw=s->sh=s->width=s->height=s->dw>>1;
#undef R
}
