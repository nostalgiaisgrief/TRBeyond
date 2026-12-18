/* Owned boat exhaust/spray 413d20; preserve control RNG order. */
static void tr3_boat_spark(Tr3Spark *s,uint32_t *random,int x,int y,int z,int speed,int yaw,int spray,int sprite,int (*sinfn)(int)){
 memset(s,0,sizeof *s);
#define R() tr3_nav_random(random)
 s->on=1;s->dr=s->dg=s->db=spray?255:64;s->fade=(R()&3)+4;s->fade_black=12-(spray<<3);s->life=s->start_life=(R()&3)+20;s->blend=2;s->dynamic=255;
 s->x=x+(R()&15)-8;s->y=y+(R()&15)-8;s->z=z+(R()&15)-8;
 s->vx=(R()&127)+((speed*sinfn(yaw))>>16)-64;s->vy=speed*12;s->vz=(R()&127)+((speed*sinfn(yaw+16384))>>16)-64;s->friction=3;s->flags=0x20a;
 if(R()&1){s->flags=0x21a;s->rotation=R()&4095;int negative=R()&1,amount=(R()&15)+16;s->rotation_speed=negative?-amount:amount;}
 s->sprite=sprite;if(!spray){s->scalar=4;int size=(R()&7)+(speed>>1)+16;s->dw=s->dh=size;s->sw=s->sh=s->width=s->height=size>>2;}
 else{s->vy=(-s->vy)>>5;s->friction=0;s->scalar=3;s->gravity=(R()&31)+32;s->sw=s->sh=s->width=s->height=s->dw=s->dh=(R()&7)+16;}
#undef R
}
