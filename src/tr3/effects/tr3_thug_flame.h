/* Owned 45e5e0: attached club flame. Node 2 is joint13 +(16,48,320). */
static void thug_flame_particle(Tr3Spark *s,uint32_t *seed,int index,int sprite){
 memset(s,0,sizeof *s);s->on=1;s->sr=255;s->sg=(tr3_nav_random(seed)&31)+48;s->sb=48;
 s->dr=(tr3_nav_random(seed)&63)+192;s->dg=(tr3_nav_random(seed)&63)+128;s->db=32;
 s->fade=(tr3_nav_random(seed)&3)+12;s->fade_black=8;s->start_life=s->life=(tr3_nav_random(seed)&7)+24;s->blend=2;s->dynamic=255;
 s->x=(tr3_nav_random(seed)&15)-8;s->z=(tr3_nav_random(seed)&15)-8;
 s->vx=(tr3_nav_random(seed)&255)-128;s->vy=-16-(tr3_nav_random(seed)&15);s->vz=(tr3_nav_random(seed)&255)-128;s->friction=5;
 if(tr3_nav_random(seed)&1){s->gravity=-16-(tr3_nav_random(seed)&31);s->max_y=-16-(tr3_nav_random(seed)&7);s->flags=0x129a;s->rotation=tr3_nav_random(seed)&4095;s->rotation_speed=(tr3_nav_random(seed)&1)?-16-(tr3_nav_random(seed)&15):16+(tr3_nav_random(seed)&15);}
 else{s->flags=0x128a;s->gravity=-16-(tr3_nav_random(seed)&31);s->max_y=-16-(tr3_nav_random(seed)&7);}
 s->pad[0]=2;s->fx=(uint8_t)index;s->sprite=(uint8_t)sprite;s->scalar=1;
 s->sw=s->width=s->sh=s->height=(tr3_nav_random(seed)&31)+64;s->dw=s->dh=s->sw>>2;
}
