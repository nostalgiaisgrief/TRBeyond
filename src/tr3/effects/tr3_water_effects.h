/* Original splash/ripple records and controllers: 42cac0/42ced0/42d080. */
typedef struct {int x,y,z;uint8_t flags,life,size,init;} Tr3Ripple;
typedef struct {int16_t x,y,z,vx;int vy;int16_t vz,minx,minz;uint8_t friction,gravity;} Tr3SplashVertex;
typedef struct {int x,y,z;uint8_t flags,life,pad[2];Tr3SplashVertex v[48];} Tr3Splash;
/* DoBloodSplat underwater branch 42e2d8 -> 42d110 shares the ripple pool. */
static void tr3_water_blood(Tr3Ripple pool[16],uint32_t *seed,int x,int y,int z){
    Tr3Hair rng={0};rng.random=*seed;int size=tr3_hair_random(&rng)&7;
    for(int i=0;i<16;i++)if(!(pool[i].flags&1)){
        Tr3Ripple *r=pool+i;r->flags=0x33;r->life=(uint8_t)((tr3_hair_random(&rng)&7)-16);r->init=1;r->size=(uint8_t)size;
        r->x=x+(tr3_hair_random(&rng)&63)-32;r->y=y;r->z=z+(tr3_hair_random(&rng)&63)-32;break;
    }
    *seed=rng.random;
}
static void tr3_ripple_create(Tr3Ripple pool[16],Tr3Hair *rng,int x,int y,int z,int size,int flags){
    Tr3Ripple *r=NULL;for(int i=0;i<16;i++)if(!(pool[i].flags&1)){r=pool+i;break;}if(!r)return;
    r->flags=size<0?(flags?19:3):1;if(size<0)size=-size;
    r->life=(tr3_hair_random(rng)&15)+48;r->init=1;r->size=(uint8_t)size;
    r->x=x+(tr3_hair_random(rng)&127)-64;r->y=y;r->z=z+(tr3_hair_random(rng)&127)-64;
}
static void tr3_ripple_tick(Tr3Ripple pool[16]){
    for(int i=0;i<16;i++){Tr3Ripple *r=pool+i;if(!(r->flags&1))continue;
        if(r->size<254)r->size+=2;
        if(!r->init){r->life-=2;if(r->life>250)r->flags=0;}
        else if(r->init<r->life){r->init+=4;if(r->init>=r->life)r->init=0;}
    }
}
static void tr3_splash_create(Tr3Splash pool[4],const uint8_t setup[48]){
    Tr3Splash *s=NULL;for(int i=0;i<4;i++)if(!(pool[i].flags&1)){s=pool+i;break;}if(!s)return;
    s->x=tr3_i32(setup);s->y=tr3_i32(setup+4);s->z=tr3_i32(setup+8);s->flags=tr3_i16(setup+46)==-9?67:3;s->life=63;
    const int shape[8][2]={{0,-24},{17,-17},{24,0},{17,17},{0,24},{-17,17},{-24,0},{-17,-17}};
    for(int ring=0;ring<3;ring++){
        const uint8_t *p=setup+12+ring*14;int radius=tr3_i16(p),width=tr3_i16(p+2),y=ring<2?tr3_i16(p+4):0,speed=tr3_i16(p+(ring<2?6:4));
        int vy=ring<2?tr3_i16(p+8):0,gravity=ring<2?p[10]:0,friction=ring<2?p[12]:(s->flags&64?9:p[6]);
        for(int outer=0;outer<2;outer++)for(int i=0;i<8;i++){
            Tr3SplashVertex *v=s->v+ring*16+outer*8+i;
            v->x=(int16_t)(shape[i][0]*(radius+outer*width)*2);v->z=(int16_t)(shape[i][1]*(radius+outer*width)*2);v->y=outer?y:0;
            v->vx=outer?(shape[i][0]*speed)>>3:shape[i][0]*speed/12;v->vz=outer?(shape[i][1]*speed)>>3:shape[i][1]*speed/12;
            v->vy=outer?vy:0;v->minx=v->vx>>3;v->minz=v->vz>>3;v->friction=(uint8_t)(friction-(outer?0:2));v->gravity=outer?gravity:0;
        }
    }
}
static void tr3_splash_tick(Tr3Splash pool[4]){
    for(int i=0;i<4;i++){Tr3Splash *s=pool+i;if(!(s->flags&1))continue;int landed=0;
        for(int j=0;j<48;j++){Tr3SplashVertex *v=s->v+j;
            v->x+=(v->vx>>2);v->y+=(v->vy>>6);v->z+=(v->vz>>2);
            v->vx-=v->vx>>v->friction;v->vz-=v->vz>>v->friction;
            if(v->minx<0 && v->vx>v->minx)v->vx=v->minx;
            else if(v->minx>0 && v->vx<v->minx)v->vx=v->minx;
            else if(v->minz<0 && v->vz>v->minz)v->vz=v->minz;
            else if(v->minz>0 && v->vz<v->minz)v->vz=v->minz;
            v->vy+=v->gravity*8;if(v->vy>65536)v->vy=65536;
            if(v->y>0){if(j<16)s->flags|=4;else if(j<32)s->flags|=8;v->y=0;landed=1;}
        }
        if(landed && !--s->life)s->flags=0;
    }
}
static int tr3_water_wade(Tr3Splash *splashes,Tr3Ripple *ripples,Tr3Hair *rng,const Tr3Home *previous,unsigned tick,int *cooldown){
    Tr3Home home=*previous;Tr3Level *level=home.level;int surface=tr3_home_water_height(&home);
    int room=tr3_home_visual_room(&home,home.x,home.y,home.z);
    if(surface!=-32512 && room>=0 && (level->rooms[room].flags&1)){
        const uint8_t *a=level->animations.data+home.animation*32,*f=tr3_home_frame(&home);int rate=a[4],fraction=rate?(home.frame-tr3_u16(a+16))%rate:0;
        if(fraction>rate/2)f+=a[5]*2;
        if(home.y+tr3_i16(f+4)<=surface && home.y+tr3_i16(f+6)>=surface){
            int depth=tr3_home_floor(&home,home.x,home.y,home.z)-surface;
            if(home.fall>0 && depth<474 && !*cooldown){
                struct {int x,y,z;int16_t data[18];} setup={home.x,surface,home.z,{16,12,-96,160,(int16_t)(-72*home.fall),128,7,24,24,-64,224,(int16_t)(-36*home.fall),72,8,32,32,272,9}};
                tr3_splash_create(splashes,(const uint8_t *)&setup);*cooldown=16;return 1;
            }
            if(tick&3)return 0;
            int draw=tr3_hair_random(rng)&15;
            if(!draw || home.state!=2){int size=-16-(tr3_hair_random(rng)&15);tr3_ripple_create(ripples,rng,home.x,surface,home.z,size,home.state==2);}
        }
    }
    return 0;
}

static int tr3_water_entry(Tr3Splash *splashes,const Tr3Home *home){
    int room=tr3_home_visual_room(home,home->x,home->y,home->z);
    if(room<0 || !(home->level->rooms[room].flags&1))return 0;
    Tr3Home at=*home;at.room=room;int surface=tr3_home_water_height(&at),speed=home->fall;
    struct {int x,y,z;int16_t data[18];} setup={home->x,surface,home->z,{32,8,-128,320,(int16_t)(-40*speed),160,7,48,32,-64,480,(int16_t)(-20*speed),96,8,32,128,544,9}};
    tr3_splash_create(splashes,(const uint8_t *)&setup);return 1;
}
static int tr3_water_event(Tr3Splash *splashes,Tr3Ripple *ripples,const Tr3Home *home,int entry,unsigned tick,int *cooldown,uint32_t *random){
    Tr3Hair rng={0};rng.random=*random;
    int sound=entry?tr3_water_entry(splashes,home):tr3_water_wade(splashes,ripples,&rng,home,tick,cooldown);
    *random=rng.random;
    if(sound && home->sound_sink){
        Tr3HomeSound event={33,home->room,home->x,tr3_home_water_height(home),home->z,0};
        home->sound_sink(home->sound_user,&event,random);
    }
    return sound;
}
