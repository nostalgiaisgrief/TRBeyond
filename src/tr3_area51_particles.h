/* Missile exhaust constructors 40faf0 and 40fcc0. */
static void tr3_area51_exhaust(Tr3Spark *s,uint32_t *seed,const int point[3],int velocity,int fire,int burst,int slot){
 memset(s,0,sizeof *s);s->on=1;s->blend=2;s->dynamic=255;
 if(burst){if(fire){s->dr=s->dg=s->db=64;}else{s->sr=(tr3_nav_random(seed)&31)+128;s->sg=(tr3_nav_random(seed)&31)+64;s->sb=32;s->dr=(tr3_nav_random(seed)&31)+224;s->dg=(tr3_nav_random(seed)&31)+160;s->db=32;}s->fade=16;
  if(slot){s->fade_black=(tr3_nav_random(seed)&31)+32;s->life=s->start_life=(slot>>1)+72;}else{s->fade_black=fire?32:8;s->life=s->start_life=(tr3_nav_random(seed)&7)+(fire?64:32);}
 }else{if(fire){s->sr=s->sg=(tr3_nav_random(seed)&31)+48;s->sb=(tr3_nav_random(seed)&63)+192;s->dr=(tr3_nav_random(seed)&63)+192;s->dg=(tr3_nav_random(seed)&63)+128;s->db=32;}else{s->dr=s->dg=s->db=(velocity>>5)+32;}s->fade=16-(fire?(velocity>>9):0);s->fade_black=fire?0:16;s->life=s->start_life=(tr3_nav_random(seed)&3)+60-(fire?(velocity>>8):0);}
 s->x=point[0]+(tr3_nav_random(seed)&15)-8;s->y=point[1];s->z=point[2]+(tr3_nav_random(seed)&15)-8;s->vx=(tr3_nav_random(seed)&255)-128;s->vy=burst?-(tr3_nav_random(seed)&7):(tr3_nav_random(seed)&15)+velocity;s->vz=(tr3_nav_random(seed)&255)-128;s->friction=4;
 if(burst || (tr3_nav_random(seed)&1)){s->flags=0x21a;s->rotation=tr3_nav_random(seed)&4095;int sign=tr3_nav_random(seed)&1;s->rotation_speed=sign?-16-(tr3_nav_random(seed)&15):16+(tr3_nav_random(seed)&15);}else s->flags=0x20a;
 s->scalar=burst?4:3;s->sprite=0;int size=(tr3_nav_random(seed)&63)+64+(burst?0:velocity>>5);if(size>255)size=255;s->dw=s->dh=size;s->sw=s->width=s->sh=s->height=burst?(slot?size:size>>1):size>>2;
}
