/* FlameThrower sparks 431890 and pilot flame 431a80. */
static void tr3_mines_flame_spark(Tr3Spark *s,uint32_t *random,int x,int y,int z,int vx,int vy,int vz,int fx,int sprite,int pilot){
 memset(s,0,sizeof *s);
#define R() tr3_nav_random(random)
 s->on=1;s->sr=s->sg=(R()&31)+48;s->sb=(R()&63)+192;s->dr=(R()&63)+192;s->dg=(R()&63)+128;s->db=32;
 if(pilot){s->fade=(R()&3)+12;s->fade_black=4;s->life=s->start_life=(R()&3)+20;s->blend=2;s->dynamic=255;
  s->x=(R()&31)-16;s->y=(R()&31)-16;s->z=(R()&31)-16;s->vx=(R()&31)-16;s->vy=-(R()&3);s->vz=(R()&31)-16;s->flags=0x128a;s->fx=(uint8_t)fx;s->friction=4;s->gravity=-2-(R()&3);s->max_y=-4-(R()&3);s->sprite=(uint8_t)sprite;int size=(R()&7)+32;s->dw=s->dh=size;s->width=s->height=s->sw=s->sh=size>>1;
 }else{
  int still=!vx && !vy && !vz;s->fade=still?8:6;s->fade_black=still?16:2;s->life=s->start_life=still?(R()&3)+20:(R()&1)+12;s->blend=2;s->dynamic=255;
  s->x=x+(R()&31)-16;s->y=y;s->z=z+(R()&31)-16;s->vx=vx+(R()&15)-16;s->vy=vy;s->vz=vz+(R()&15)-16;s->flags=fx>=0?0x24a:0x20a;
  if(R()&1){s->flags|=16;s->rotation=R()&4095;int negative=R()&1,amount=(R()&15)+16;s->rotation_speed=negative?-amount:amount;}
  s->fx=(uint8_t)fx;s->sprite=(uint8_t)sprite;int size=(R()&31)+64;s->scalar=still?4:fx==-2?2:3;s->sw=s->sh=s->width=s->height=size>>(still?4:5);s->dw=s->dh=size>>1;
 }
#undef R
}
/* Projectile wall splash 424830 and underwater smoke 424a10 (type 1). */
static void tr3_mines_impact_spark(Tr3Spark *s,uint32_t *random,int x,int y,int z,int sprite,int steam){
 memset(s,0,sizeof *s);s->on=1;s->dynamic=255;s->blend=2;
#define R() tr3_nav_random(random)
 if(steam){s->dr=s->dg=192;s->db=208;s->fade=8;s->fade_black=23;s->life=s->start_life=(R()&15)+32;
  s->x=x+(R()&31)-16;s->y=y+(R()&31)-16;s->z=z+(R()&31)-16;s->vx=((R()&4095)-2048)>>2;s->vy=((R()&255)-128)>>4;s->vz=((R()&4095)-2048)>>2;s->y+=32;s->friction=20;s->flags=0x21a;s->rotation=R()&4095;int neg=R()&1,amount=(R()&15)+16;s->rotation_speed=neg?-amount:amount;s->sprite=sprite;s->scalar=3;int size=(R()&31)+128;s->dw=size;s->width=s->sw=size>>2;size+=(R()&31)+32;s->dh=size;s->height=s->sh=size>>3;
 }else{s->sr=255;s->sg=(R()&31)+48;s->sb=48;s->dr=(R()&63)+192;s->dg=(R()&63)+128;s->db=32;s->fade=(R()&3)+8;s->fade_black=8;s->life=s->start_life=(R()&7)+20;
  s->x=x+(R()&31)-16;s->y=y;s->z=z+(R()&31)-16;s->vx=(R()&255)-128;s->vy=-16-(R()&15);s->vz=(R()&255)-128;s->friction=5;int rotate=R()&1;s->gravity=-16-(R()&31);s->max_y=-16-(R()&7);s->flags=rotate?0x21a:0x20a;
  if(rotate){s->rotation=R()&4095;int neg=R()&1,amount=(R()&15)+16;s->rotation_speed=neg?-amount:amount;}s->scalar=2;s->sprite=sprite;int size=(R()&31)+128;s->width=s->height=s->sw=s->sh=size;s->dw=s->dh=size>>4;
 }
#undef R
}
