/* ControlTonyFireBall 46c860 and TriggerFireBallFlame 46cd00. */
static int home_tony_random(uint32_t *random){*random=*random*0x41c64e6du+12345;return (*random>>10)&32767;}
static void home_lara_burn(Tr3Home *at);
static void home_tony_flame(Tr3Home *at,int index,int type,int vx,int vy,int vz,Tr3Hair *rng){
 Tr3Bubble *b=home_bubbles+index;if(abs(at->x-b->x)>16384 || abs(at->z-b->z)>16384)return;
 Tr3Spark *s=tr3_spark_allocate(home_sparks,&home_spark_cursor);memset(s,0,sizeof *s);
#define R() tr3_hair_random(rng)
 s->on=1;s->sr=255;s->sg=(R()&31)+48;s->sb=48;s->dr=(R()&63)+192;s->dg=(R()&63)+128;s->db=32;s->fade=(R()&3)+12;s->fade_black=8;s->life=s->start_life=(R()&7)+24;s->blend=2;s->dynamic=255;
 s->x=(R()&15)-8;s->z=(R()&15)-8;s->vx=vx+(R()&255)-128;s->vy=vy;s->vz=vz+(R()&255)-128;s->friction=5;s->flags=0x24a;
 if(R()&1){s->flags|=16;s->rotation=R()&4095;int negative=R()&1,amount=(R()&15)+16;s->rotation_speed=negative?-amount:amount;}
 s->fx=(uint8_t)index;s->sprite=(uint8_t)home_water_sprite;s->scalar=1;int size=(R()&31)+64;s->sw=s->sh=s->width=s->height=size;s->dw=s->dh=size>>2;
 if(type<2){s->gravity=(R()&31)+16;s->max_y=(R()&15)+48;s->scalar=2;s->vy=(int16_t)(-s->vy*16);}
 else if(type==3){s->gravity=-16-(R()&31);s->max_y=-64-(R()&31);s->scalar=2;s->vy=(int16_t)(s->vy*16);}
 else if(type==2)s->scalar=2;
#undef R
}
static void home_tony_fire_tick(Tr3Home *at,int index,uint32_t *random){
 Tr3Bubble *b=home_bubbles+index;int x=b->x,y=b->y,z=b->z,type=b->counter;Tr3Hair rng={0};rng.random=*random;
 if(type<2){b->fall+=(b->fall>>3)+1;if(b->fall< -4096)b->fall=-4096;b->y+=b->fall;}
 else if(type==3){b->fall+=2;b->y+=b->fall;}
 else{if(type!=2 && b->speed>48)b->speed--;b->fall+=b->flag;if(b->fall>512)b->fall=512;b->y+=b->fall>>1;b->z+=(b->speed*tr3_hair_sin(b->yaw+16384))>>14;b->x+=(b->speed*tr3_hair_sin(b->yaw))>>14;}
 if((visual_tick*4)&4)home_tony_flame(at,index,type,type<2 || type==3?0:(x-b->x)*8,type<2 || type==3?0:(y-b->y)*8,type<2 || type==3?0:(z-b->z)*8,&rng);
 *random=rng.random;Tr3Home probe=*at;probe.room=b->room;int room=tr3_home_visual_room(&probe,b->x,b->y,b->z),floor=tr3_home_floor(&probe,b->x,b->y,b->z),ceiling=tr3_home_ceiling(&probe,b->x,b->y,b->z);
 if(b->y>=floor || b->y<ceiling){
  if(type<4){
   tr3_home_explosion(at,x,y,z,3,-2,0,b->room);if(type<2)for(int n=0;n<2;n++)tr3_home_explosion(at,x,y,z,3,-1,0,b->room);
   int pos[]={x,y,z},count=type==2?7:3,child=type==2?5:type==3?6:4;
   for(int n=0;n<count;n++)tr3_home_tony_fire(at,child,pos,b->room,b->yaw,32+4*n);
   if(type<2){
    int targetroom=tr3_home_visual_room(at,at->x,at->y,at->z),py=tr3_home_ceiling(at,at->x,at->y,at->z)+256;
    pos[0]=at->x+(home_tony_random(random)&1023)-512;pos[1]=py;pos[2]=at->z+(home_tony_random(random)&1023)-512;
    tr3_home_explosion(at,pos[0],pos[1],pos[2],3,-2,0,targetroom);tr3_home_tony_fire(at,3,pos,targetroom,0,0);
   }
  }
  home_fx_kill(index);return;
 }
 if(room<0 || (at->level->rooms[room].flags&1)){home_fx_kill(index);return;}
 int dx=b->x-at->x,dz=b->z-at->z,dy=b->y-at->y;
 if(!at->burning && abs(dx)<=200 && abs(dz)<=200 && abs(dy)<=3072 && dx*dx+dz*dz<=40000 && dy>=tr3_home_frame_bound(at,4) && dy<=tr3_home_frame_bound(at,6)+100){at->hit=1;home_fx_kill(index);at->health=(int16_t)(at->health-200);home_lara_burn(at);return;}
 /* Original passes Lara's room to EffectNewRoom when the projectile crosses a portal. */
 if(room!=b->room)b->room=(int16_t)at->room;
 const int falloff[]={16,0,14,9,7,7,7};if((unsigned)type<7 && falloff[type]){int r=home_tony_random(random),v[]={b->x,b->y,b->z,falloff[type],31-((r>>4)&3),24-((r>>6)&3),r&7};home_light_event(NULL,v);}
}
