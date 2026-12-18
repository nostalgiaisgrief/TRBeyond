/* Owned Willard hand (472fe0) and plasma (473570) spark constructors. */
static void tr3_willard_spark(Tr3Spark *s,uint32_t *r,int hand,int slot,int node,int size,int vx,int vy,int vz,int sprite){
 memset(s,0,sizeof *s);s->on=1;s->blend=2;s->dynamic=255;s->sprite=sprite;s->fx=slot;
 s->sg=255;s->sb=(tr3_nav_random(r)&31)+48;s->sr=48;s->dg=(tr3_nav_random(r)&63)+192;s->dr=32;s->db=(tr3_nav_random(r)&63)+128;s->fade=(tr3_nav_random(r)&3)+12;s->fade_black=8;s->life=s->start_life=(tr3_nav_random(r)&7)+24;
 s->x=(tr3_nav_random(r)&15)-8;s->z=(tr3_nav_random(r)&15)-8;
 if(hand){s->vx=(tr3_nav_random(r)&31)-16;s->vy=(tr3_nav_random(r)&7)+8;s->vz=(tr3_nav_random(r)&31)-16;s->friction=3;s->flags=0x128a;}
 else{s->vx=2*((tr3_nav_random(r)&255)+vx)-256;s->vy=(tr3_nav_random(r)&511)-256;s->vz=2*((tr3_nav_random(r)&255)+vz)-256;s->friction=85;s->flags=0x24a;}
 if(tr3_nav_random(r)&1){s->flags|=16;tr3_tinnos_rotation(s,r);}
 if(hand){s->gravity=(tr3_nav_random(r)&7)+8;s->max_y=(tr3_nav_random(r)&7)+16;s->pad[0]=node;s->scalar=1;size+=tr3_nav_random(r)&15;}
 else if(size>=0)s->scalar=3;
 else{s->scalar=size< -2?4:2;size=(tr3_nav_random(r)&15)+16;s->vx=(tr3_nav_random(r)&255)+vx-128;s->vy=vy;s->vz=(tr3_nav_random(r)&255)+vz-128;s->friction=5;}
 s->sw=s->sh=s->width=s->height=size;s->dw=s->dh=size>>(hand?2:3);
}
