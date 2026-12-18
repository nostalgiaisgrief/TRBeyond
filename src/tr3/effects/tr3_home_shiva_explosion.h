/* Owned TriggerExplosionSparks 42ab80, dry type used by Shiva; smoke 42af20/42b130. */
void tr3_home_explosion(Tr3Home *h,int x,int y,int z,int extra,int dynamic,int underwater,int room){
 int green=underwater==2;underwater=underwater==1;
 if(abs(h->x-x)>16384 || abs(h->z-z)>16384)return;HomeWorld *w=h->level->home_world;uint32_t *rng=&w->control_random;Tr3Spark s={0};int sprite=0;
 for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *p=h->level->sequences.data+8*i;if(tr3_u32(p)==296){sprite=tr3_i16(p+6);break;}}
#define R() tr3_nav_random(rng)
 s.on=1;s.sr=255;if(underwater){s.sg=(R()&63)+128;s.sb=32;s.dr=192;s.dg=(R()&31)+64;s.db=0;}else{s.sg=(R()&15)+32;s.dr=(R()&63)+192;s.dg=(R()&63)+128;s.db=32;}s.fade=underwater?7:8;s.fade_black=underwater?8:16;s.life=s.start_life=(R()&7)+(underwater?16:24);s.blend=2;if(underwater)s.node=(uint8_t)room;
 const int delays[]={0,4,7,10};s.extras=(uint8_t)((((R()&7)+delays[extra]-4)<<3)|extra);s.dynamic=(uint8_t)dynamic;
 s.x=x+(R()&31)-16;s.y=y+(R()&31)-16;s.z=z+(R()&31)-16;s.vx=(R()&4095)-2048;s.vy=(R()&4095)-2048;s.vz=(R()&4095)-2048;
 int spread=dynamic==-2 && !underwater?511:31,offset0=spread==511?256:16;s.x=x+(R()&spread)-offset0;s.y=y+(R()&spread)-offset0;s.z=z+(R()&spread)-offset0;s.friction=underwater?0x11:0x33;s.flags=underwater?0xa0a:0x20a;
 if(R()&1){s.flags|=16;s.rotation=R()&4095;s.rotation_speed=(int8_t)(R()+128);}s.scalar=3;s.sprite=(uint8_t)sprite;
 int size=(R()&15)+40;s.sw=s.width=size;s.dw=size*2;size+=(R()&7)+8;s.sh=s.height=size;s.dh=size*2;
 if(green){uint8_t red=s.sr;s.sr=s.sb;s.sb=s.sg;s.sg=red;red=s.dr;s.dr=s.db;s.db=s.dg;s.dg=red;s.flags|=0x2000;}
 if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
 if(green)return;
 memset(&s,0,sizeof s);s.on=1;s.sr=s.sg=s.sb=144;s.dr=s.dg=s.db=64;s.fade=extra?2:8;s.fade_black=extra?8:64;s.life=s.start_life=extra?(R()&3)+10:(R()&31)+96;s.blend=underwater && !extra?2:3;s.dynamic=255;if(underwater && !extra){s.sr=s.sg=s.sb=0;s.dr=s.dg=192;s.db=208;}
 int mask=extra?511:31,offset=extra?256:16;s.x=x+(R()&mask)-offset;s.y=y+(R()&mask)-offset;s.z=z+(R()&mask)-offset;
 s.vx=((R()&4095)-2048)>>2;s.vy=(R()&255)-128;s.vz=((R()&4095)-2048)>>2;s.friction=underwater?(extra?2:0x14):6;if(underwater && !extra){s.vy>>=4;s.y+=32;}s.flags=0x21a;s.rotation=R()&4095;
 if(extra)s.rotation_speed=(R()&15)+16;else{int negative=R()&1,rate=(R()&15)+16;s.rotation_speed=negative?-rate:rate;}
 s.sprite=(uint8_t)sprite;s.scalar=extra?1:3;if(!underwater || extra){s.gravity=-3-(R()&3);s.max_y=-4-(R()&3);}size=(R()&31)+128;s.dw=size;s.sw=s.width=size>>2;size+=(R()&31)+32;s.dh=size;s.sh=s.height=size>>3;
 if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
#undef R
}

void tr3_home_shiva_explosion(Tr3Home *h,int x,int y,int z,int extra,int dynamic){tr3_home_explosion(h,x,y,z,extra,dynamic,0,h->room);}
