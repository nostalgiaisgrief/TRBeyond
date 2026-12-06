/* Antarctica emitter particles 463700. Keep original RNG order and FX attachment. */
static void tr3_antarctica_emitter_spark(Tr3Spark *s,uint32_t *random,int x,int y,int z,int vx,int vy,int vz,int fx,int sprite){
 memset(s,0,sizeof *s);
#define R() tr3_nav_random(random)
 s->on=1;s->sr=(R()&63)+128;s->sg=(R()&63)+128;s->sb=32;s->dr=(R()&15)+32;s->dg=(R()&15)+32;
 int still=!vx && !vy && !vz;s->fade=still?8:6;s->fade_black=still?16:2;s->life=s->start_life=still?(R()&3)+28:(R()&1)+16;
 s->blend=2;s->dynamic=255;s->x=x+(R()&31)-16;s->y=y;s->z=z+(R()&31)-16;s->vx=vx+(R()&15)-16;s->vy=vy;s->vz=vz+(R()&15)-16;
 s->flags=fx>=0?0x24a:0x20a;
 if(R()&1){s->flags|=16;s->rotation=R()&4095;int negative=R()&1,amount=(R()&15)+16;s->rotation_speed=negative?-amount:amount;}
 s->fx=(uint8_t)fx;s->sprite=(uint8_t)sprite;int size=(R()&31)+48;
 s->scalar=still?4:fx==-2?2:3;s->sw=s->sh=s->width=s->height=size>>(still?4:5);s->dw=s->dh=size>>1;
#undef R
}
