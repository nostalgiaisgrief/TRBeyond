/* Owned executable flame/smoke constructors 42b780 and 42b2f0. Caller performs
   the original +/-16384 X/Z distance gate before allocating a particle. */
static Tr3Spark *tr3_spark_allocate(Tr3Spark pool[192],unsigned *cursor){
    unsigned slot=*cursor;
    for(int n=0;n<192;n++){
        if(!pool[slot].on){*cursor=(slot+1)&191;return pool+slot;}
        slot=slot==191?0:slot+1;
    }
    int life=4095;slot=0;
    for(unsigned i=0;i<192;i++)if(pool[i].start_life<life && pool[i].dynamic==255 && (!(pool[i].flags&4) || (i&1))){slot=i;life=pool[i].start_life;}
    *cursor=(slot+1)&191;return pool+slot;
}
static void tr3_fire_glow(Tr3Spark *s,Tr3Hair *rng,int x,int y,int z,int size,int sprite){
    memset(s,0,sizeof *s);s->on=1;s->sr=s->dr=(tr3_hair_random(rng)&63)+192;s->sg=s->dg=(tr3_hair_random(rng)&63)+128;s->sb=s->db=64;
    s->fade=1;s->life=s->start_life=2;s->blend=2;s->dynamic=255;
    s->x=x+(tr3_hair_random(rng)&7)-4;s->y=y;s->z=z+(tr3_hair_random(rng)&7)-4;
    s->flags=0x20a;s->sprite=(uint8_t)sprite;s->scalar=2;
    s->sw=s->sh=s->dw=s->dh=s->width=s->height=(uint8_t)size;
}
static void tr3_flame_spark(Tr3Spark *s,Tr3Hair *rng,int x,int y,int z,int fx,int type,int sprite){
    memset(s,0,sizeof *s);s->on=1;
    if(type==254){
        s->sg=255;s->sb=(tr3_hair_random(rng)&31)+48;s->sr=48;
        s->dg=(tr3_hair_random(rng)&63)+192;s->db=(tr3_hair_random(rng)&63)+128;s->dr=32;
    }else{
        if(type==2){s->sr=s->sg=(tr3_hair_random(rng)&31)+48;s->sb=(tr3_hair_random(rng)&63)+192;}
        else{s->sr=255;s->sg=(tr3_hair_random(rng)&31)+48;s->sb=48;}
        s->dr=(tr3_hair_random(rng)&63)+192;s->dg=(tr3_hair_random(rng)&63)+128;s->db=32;
    }
    if(fx!=-1){s->fade=(tr3_hair_random(rng)&3)+8;s->fade_black=16;s->life=(tr3_hair_random(rng)&3)+28;}
    else if(type==2 || type==254 || type==255){s->fade=(tr3_hair_random(rng)&3)+5;s->fade_black=6;s->life=(tr3_hair_random(rng)&3)+(type>=254?24:16);}
    else{s->fade=(tr3_hair_random(rng)&3)+20;s->fade_black=8;s->life=(tr3_hair_random(rng)&7)+40;}
    s->start_life=s->life;s->blend=2;s->dynamic=255;
    int mask=fx!=-1 || type<=1?31:type>=254?63:15,offset=(mask+1)/2;
    s->x=(fx!=-1?0:x)+(tr3_hair_random(rng)&mask)-offset;s->y=fx!=-1?0:y;
    s->z=(fx!=-1?0:z)+(tr3_hair_random(rng)&mask)-offset;
    if(type==2){s->vx=(tr3_hair_random(rng)&31)-16;s->vy=-1024-(tr3_hair_random(rng)&511);s->vz=(tr3_hair_random(rng)&31)-16;s->friction=0x44;}
    else{s->vx=(tr3_hair_random(rng)&255)-128;s->vy=-16-(tr3_hair_random(rng)&15);s->vz=(tr3_hair_random(rng)&255)-128;s->friction=type==1?0x33:5;}
    int rotating=tr3_hair_random(rng)&1;
    s->flags=fx!=-1?0x24a:0x20a;if(fx!=-1)s->fx=(uint8_t)fx;
    s->gravity=(fx!=-1?-32:-16)-(tr3_hair_random(rng)&(fx!=-1?63:31));
    s->max_y=(fx!=-1?-24:-16)-(tr3_hair_random(rng)&7);
    if(rotating){s->flags|=16;s->rotation=tr3_hair_random(rng)&4095;int negative=tr3_hair_random(rng)&1;int amount=(tr3_hair_random(rng)&15)+16;s->rotation_speed=negative?-amount:amount;}
    s->scalar=2;s->sprite=(uint8_t)sprite;
    int size;
    if(type==0)size=(tr3_hair_random(rng)&31)+128;
    else if(type==1)size=(tr3_hair_random(rng)&31)+64;
    else if(type>=254)size=(tr3_hair_random(rng)&15)+48;
    else{s->max_y=0;s->gravity=0;size=(tr3_hair_random(rng)&31)+32;}
    s->sw=s->sh=s->width=s->height=(uint8_t)size;s->dw=s->dh=(uint8_t)(size>>(type==2?2:4));
}
static void tr3_smoke_spark(Tr3Spark *s,Tr3Hair *rng,int x,int y,int z,int fx,int type,int sprite){
    memset(s,0,sizeof *s);s->on=1;s->dr=s->dg=s->db=32;
    if(fx!=-1){s->fade=(tr3_hair_random(rng)&3)+4;s->fade_black=12;s->life=(tr3_hair_random(rng)&3)+20;}
    else if(type==255){s->fade=(tr3_hair_random(rng)&3)+16;s->fade_black=8;s->life=(tr3_hair_random(rng)&7)+28;}
    else{s->fade=(tr3_hair_random(rng)&7)+32;s->fade_black=16;s->life=(tr3_hair_random(rng)&15)+57;}
    s->start_life=s->life;s->blend=2;s->dynamic=255;
    s->x=x+(tr3_hair_random(rng)&15)-8;s->y=y-(tr3_hair_random(rng)&127)-256;s->z=z+(tr3_hair_random(rng)&15)-8;
    s->vx=(tr3_hair_random(rng)&255)-128;s->vy=-16-(tr3_hair_random(rng)&15);s->vz=(tr3_hair_random(rng)&255)-128;s->friction=4;
    s->flags=0x20a;
    if(tr3_hair_random(rng)&1){s->flags|=16;s->rotation=tr3_hair_random(rng)&4095;int negative=tr3_hair_random(rng)&1;int amount=(tr3_hair_random(rng)&15)+16;s->rotation_speed=negative?-amount:amount;}
    s->sprite=(uint8_t)sprite;s->scalar=3;s->gravity=-16-(tr3_hair_random(rng)&15);s->max_y=-8-(tr3_hair_random(rng)&7);
    int size=(tr3_hair_random(rng)&63)+64;s->dw=s->dh=(uint8_t)size;s->sw=s->sh=s->width=s->height=(uint8_t)(size>>2);
}
/* Stationary fire FX modes 0 and 1 in 46f370. Burning-Lara mode and damage
   handling belong to the actor controller, not this visual emission pass. */
static void tr3_fire_emitter(Tr3Spark pool[192],unsigned *cursor,Tr3Hair *rng,int x,int y,int z,int yaw,int type,unsigned wibble,int lara_x,int lara_z,int sprite){
    int random=tr3_hair_random(rng),dx=0,dz=0;
    if(type==1){unsigned a=((unsigned)yaw>>3)&8190;dx=tr3_visual_trig[a]*288>>12;dz=tr3_visual_trig[a+1]*288>>12;}
    if(type==0 && !(wibble&12) && abs(x-lara_x)<=16384 && abs(z-lara_z)<=16384){
        tr3_flame_spark(tr3_spark_allocate(pool,cursor),rng,x,y,z,-1,0,sprite);
        tr3_smoke_spark(tr3_spark_allocate(pool,cursor),rng,x,y,z,-1,0,sprite);
    }
    int size=(tr3_hair_random(rng)&15)+(type?32:96),gx=x+dx,gz=z+dz;
    if(abs(gx-lara_x)<=16384 && abs(gz-lara_z)<=16384)tr3_fire_glow(tr3_spark_allocate(pool,cursor),rng,gx,y-(type?192:0),gz,size,sprite);
    if(type==1 && !(wibble&24) && abs(gx-lara_x)<=16384 && abs(gz-lara_z)<=16384){
        tr3_flame_spark(tr3_spark_allocate(pool,cursor),rng,gx,y-224,gz,-1,1,sprite);
        tr3_smoke_spark(tr3_spark_allocate(pool,cursor),rng,gx,y,gz,-1,1,sprite);
    }
    if(tr3_dynamic_count<32)tr3_dynamic_lights[tr3_dynamic_count++]=(Tr3DynamicLight){x+((random&15)<<5),y+((random&240)*2),z+((random>>3)&480),(uint16_t)((16-type*4)*256),0,1,(uint8_t)((random&7)+24),(uint8_t)(((random>>4)&3)+12),0};
}
