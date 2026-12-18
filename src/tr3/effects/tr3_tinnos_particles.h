/* Owned wasp light, claw charge/projectile, and dragon flame spark constructors. */
static void tr3_tinnos_rotation(Tr3Spark *s,uint32_t *r){s->rotation=tr3_nav_random(r)&4095;int negative=tr3_nav_random(r)&1,n=tr3_nav_random(r)&15;s->rotation_speed=negative?-16-n:16+n;}
static void tr3_tinnos_spark(Tr3Spark *s,uint32_t *r,int kind,int slot,int sprite,int mode,int vy){
 memset(s,0,sizeof *s);s->on=1;s->blend=2;s->dynamic=255;s->sprite=(uint8_t)sprite;s->fx=(uint8_t)slot;
 if(kind==0){s->sg=(tr3_nav_random(r)&63)+32;s->sb=s->sg>>1;s->sr=s->sg>>2;s->dg=(uint8_t)((tr3_nav_random(r)&31)-32);s->dr=s->dg>>2;s->db=s->dg>>1;s->fade=4;s->fade_black=2;s->life=s->start_life=8;s->x=(tr3_nav_random(r)&15)-8;s->y=(tr3_nav_random(r)&15)-8;s->z=(tr3_nav_random(r)&127)-64;s->vx=(tr3_nav_random(r)&31)-16;s->vy=(tr3_nav_random(r)&31)-16;s->vz=(tr3_nav_random(r)&31)-16;s->friction=34;s->flags=0x108a;s->pad[0]=1;s->scalar=3;s->sw=s->sh=s->width=s->height=(tr3_nav_random(r)&3)+3;s->dw=s->dh=s->sw>>1;return;}
 s->sb=255;s->sg=(tr3_nav_random(r)&31)+48;s->sr=48;s->db=(uint8_t)((tr3_nav_random(r)&63)-64);s->dr=32;s->dg=(tr3_nav_random(r)&63)+128;s->fade=(tr3_nav_random(r)&3)+12;s->fade_black=8;s->life=s->start_life=(tr3_nav_random(r)&7)+24;
 s->x=(tr3_nav_random(r)&15)-8;s->z=(tr3_nav_random(r)&15)-8;
 if(kind==1){s->vx=(tr3_nav_random(r)&31)-16;s->vy=(tr3_nav_random(r)&15)+16;s->vz=(tr3_nav_random(r)&31)-16;s->friction=3;s->flags=0x128a;}
 else{s->vx=(tr3_nav_random(r)&255)-128;s->vy=(int16_t)vy;s->vz=(tr3_nav_random(r)&255)-128;s->friction=5;s->flags=0x24a;}
 if(tr3_nav_random(r)&1){s->flags|=16;tr3_tinnos_rotation(s,r);}
 if(kind==1){s->gravity=(tr3_nav_random(r)&31)+16;s->max_y=(tr3_nav_random(r)&7)+16;s->pad[0]=6;}
 s->scalar=1;s->sw=s->sh=s->width=s->height=(tr3_nav_random(r)&31)+64;s->dw=s->dh=s->sw>>2;
 if(kind==2 && !mode){s->vy=(tr3_nav_random(r)&511)-256;s->vx*=2;s->vz*=2;s->scalar=2;s->dw>>=1;s->dh>>=1;s->friction=85;}
}
static void tr3_tinnos_dragon_spark(Tr3Spark *s,uint32_t *r,const int *p,int yaw,int speed,int sprite){
 memset(s,0,sizeof *s);s->on=1;s->sr=s->sg=(tr3_nav_random(r)&31)+48;s->sb=(uint8_t)((tr3_nav_random(r)&63)-64);s->dr=(uint8_t)((tr3_nav_random(r)&63)-64);s->db=32;s->dg=(tr3_nav_random(r)&63)+128;s->fade=(tr3_nav_random(r)&3)+12;s->fade_black=8;s->life=s->start_life=(tr3_nav_random(r)&7)+28;s->blend=2;s->dynamic=255;
 s->x=p[0]+(tr3_nav_random(r)&31)-16;s->y=p[1]+(tr3_nav_random(r)&31)-16;s->z=p[2]+(tr3_nav_random(r)&31)-16;int v=speed-tr3_nav_random(r)%((speed>>3)+1);
 s->vx=((sine(yaw)*v)>>13)+(tr3_nav_random(r)&127)-64;s->vy=(tr3_nav_random(r)&7)+6;s->vz=((sine(yaw+16384)*v)>>13)+(tr3_nav_random(r)&127)-64;s->friction=4;s->flags=0x20a;
 if(tr3_nav_random(r)&1){s->flags|=16;s->rotation=tr3_nav_random(r)&4095;s->rotation_speed=(tr3_nav_random(r)&63)-32;}
 s->gravity=-8-(tr3_nav_random(r)&15);s->max_y=-8-(tr3_nav_random(r)&7);s->sprite=(uint8_t)sprite;s->scalar=3;s->dw=s->dh=(tr3_nav_random(r)&15)+(v>>4);s->sw=s->sh=s->width=s->height=s->dw>>2;
}
