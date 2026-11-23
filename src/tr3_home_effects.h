#include "tr3_water_effects.h"
#include "tr3_particles.h"
#include "tr3_light_objects.h"
#include "tr3_fire_particles.h"
#include "tr3_flare_particles.h"
static Tr3Spark home_sparks[192];static unsigned home_spark_cursor;
static int home_water_sprite=-1,home_splash_cooldown;
static int home_light_phase[1024];
static void home_lights_tick(void){
    tr3_dynamic_count=0;
    int gun[7];if(tr3_home_gun_light(&home,gun))tr3_dynamic_lights[tr3_dynamic_count++]=(Tr3DynamicLight){gun[0],gun[1],gun[2],gun[3]*256,0,1,(uint8_t)gun[4],(uint8_t)gun[5],(uint8_t)gun[6]};
    const int (*flare)[7];int flare_count=tr3_home_flare_lights(&home,&flare);
    for(int i=0;i<flare_count && tr3_dynamic_count<32;i++)tr3_dynamic_lights[tr3_dynamic_count++]=(Tr3DynamicLight){flare[i][0],flare[i][1],flare[i][2],flare[i][3]*256,0,1,(uint8_t)flare[i][4],(uint8_t)flare[i][5],(uint8_t)flare[i][6]};
    for(unsigned i=0;i<level->items.count && i<1024;i++){
        const Tr3HomeItem *p=tr3_home_item(&home,i);if(!p)continue;
        if((p->object==330 || p->object==331) && p->active && p->visual_active){
            tr3_fire_emitter(home_sparks,&home_spark_cursor,&home_hair,p->x,p->y,p->z,p->yaw,p->object==331,visual_tick*4,home.x,home.z,home_water_sprite);continue;
        }
        if(p->object!=319)continue;
        int rgb[3];if(!tr3_flicker_light(home_light_phase+i,p->active && p->visual_active,visual_tick*4,&home_hair,rgb))continue;
        if(tr3_dynamic_count<32)tr3_dynamic_lights[tr3_dynamic_count++]=(Tr3DynamicLight){p->x,p->y,p->z,16*256,0,1,(uint8_t)rgb[0],(uint8_t)rgb[1],(uint8_t)rgb[2]};
    }
}
static Tr3Ripple home_ripples[16];static Tr3Splash home_splashes[4];
static Tr3Bubble home_bubbles[256];static uint8_t home_bubble_alive[256];
static void home_effects_init(void){
    memset(home_light_phase,0,sizeof home_light_phase);tr3_dynamic_count=0;home_spark_cursor=0;
    memset(home_ripples,0,sizeof home_ripples);memset(home_splashes,0,sizeof home_splashes);home_water_sprite=-1;home_splash_cooldown=0;
    memset(home_bubbles,0,sizeof home_bubbles);memset(home_bubble_alive,0,sizeof home_bubble_alive);memset(home_sparks,0,sizeof home_sparks);
    for(unsigned i=0;i<level->sequences.count;i++){const uint8_t *p=level->sequences.data+8*i;if(tr3_u32(p)==296)home_water_sprite=tr3_i16(p+6);}
}
static void home_effects_tick(const Tr3Home *previous){
    int wind[2]={0,0};
    const Tr3Spark *impacts;int impact_count=tr3_home_impact_sparks(&home,&impacts);
    for(int i=0;i<impact_count;i++)*tr3_spark_allocate(home_sparks,&home_spark_cursor)=impacts[i];
    for(int i=0;i<192;i++)tr3_spark_tick(home_sparks+i,wind,home_water_sprite);
    /* DrawLara 42926c and DrawFlare 44bc91 emission, once per game tick. */
    for(unsigned index=0;index<=tr3_home_item_count(&home);index++){
        int p[3],v[3],m[12];
        if(!index){
            if(!tr3_home_flare_burning(&home))continue;
            tr3_home_visual_joint(&home,13,0,m);int length=(tr3_hair_random(&home_hair)&255)+1024;
            for(int j=0;j<3;j++){p[j]=(int)(((int64_t)m[j*4]*8+(int64_t)m[j*4+1]*36+(int64_t)m[j*4+2]*32+m[j*4+3])>>14);v[j]=(int)(((int64_t)m[j*4]*8+(int64_t)m[j*4+1]*36+(int64_t)m[j*4+2]*length+m[j*4+3])>>14)-p[j];}
        }else{
            const Tr3HomeItem *item=tr3_home_item(&home,index-1);if(!item || item->object!=179 || item->status>=2 || !item->visual_active)continue;
            /* Flare model local offset (-6,6,32); velocity is another local
               translation, transformed by its pitch/yaw/roll. */
            int raw[3];raw[2]=(tr3_hair_random(&home_hair)&511)+512;raw[1]=(tr3_hair_random(&home_hair)&127)-64;raw[0]=(tr3_hair_random(&home_hair)&127)-64;
            p[0]=-6;p[1]=6;p[2]=32;tr3_home_object_point(item,p);tr3_home_object_point(item,raw);
            v[0]=raw[0]-item->x;v[1]=raw[1]-item->y;v[2]=raw[2]-item->z;
        }
        if(abs(p[0]-home.x)>16384 || abs(p[2]-home.z)>16384)continue;
        for(int j=0;j<(tr3_hair_random(&home_hair)&3)+4;j++){
            Tr3Spark *spark=tr3_spark_allocate(home_sparks,&home_spark_cursor),*smoke=j>=4?tr3_spark_allocate(home_sparks,&home_spark_cursor):NULL;
            tr3_flare_spark(spark,smoke,&home_hair,p,v,home_water_sprite);
        }
    }
    for(int i=0;i<256;i++)if(home_bubble_alive[i]){
        Tr3Bubble *b=home_bubbles+i;
        if(!tr3_bubble_tick(b,&home,home_ripples,&home_hair)){
            home_bubble_alive[i]=0;
            /* DetatchSpark 429f00 kills bubble particles (flag 1024). */
            for(int j=0;j<192;j++){Tr3Spark *s=home_sparks+j;if(s->on && (s->flags&64) && s->fx==i){if(s->flags&1024)s->on=0;else{s->x+=b->x;s->y+=b->y;s->z+=b->z;s->flags&=~64;}}}
        }
    }
    int splash_sounds=tr3_water_effects_tick(home_splashes,home_ripples,&home_hair,previous,&home,visual_tick,&home_splash_cooldown);
    /* SetupSplash 42cac0 emits sample 33 even when its visual pool is full. */
    for(int bit=1;bit<=2;bit<<=1)if(splash_sounds&bit){
        Tr3Home source=bit==1?*previous:home;
        play_home_effect(33,source.room,previous->x,tr3_home_water_height(&source),previous->z);
    }
    for(int event=0;event<home.bubble_events;event++){
        int *p=home.bubble_points[event],count=(tr3_hair_random(&home_hair)&3)+2;Tr3Home at=home;at.room=p[3];
        int room=tr3_home_visual_room(&at,p[0],p[1],p[2]);if(room<0 || !(level->rooms[room].flags&1))continue;
        while(count-->0){
            int id=0;while(id<256 && home_bubble_alive[id])id++;if(id==256)break;
            Tr3Bubble *b=home_bubbles+id;b->x=p[0];b->y=p[1];b->z=p[2];b->room=(int16_t)p[3];b->object=297;
            b->speed=(tr3_hair_random(&home_hair)&255)+64;b->counter=(tr3_hair_random(&home_hair)&31)+32;b->flag=b->frame=0;home_bubble_alive[id]=1;
            {Tr3Spark *spark=tr3_spark_allocate(home_sparks,&home_spark_cursor);int sprite=-1;for(unsigned k=0;k<level->sequences.count;k++){const uint8_t *s=level->sequences.data+8*k;if(tr3_u32(s)==297)sprite=tr3_i16(s+6);}tr3_bubble_spark(spark,&home_hair,8,8,id,sprite);}
        }
    }
}
static void home_water_quad(int sprite,const double p[4][3],const int shade[4]){
    if(sprite<0 || (unsigned)sprite>=level->sprites.count)return;
    const uint8_t *sp=level->sprites.data+sprite*16;glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);
    double u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.,du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;
    glBegin(GL_QUADS);for(int i=0;i<4;i++){float c=shade[i]/31.f;glColor3f(c,c,c);glTexCoord2d(u+(i==1 || i==2)*du,v+(i>=2)*dv);glVertex3dv(p[i]);}glEnd();
}
/* DrawGunFlash's local-origin sprite (40cd20, flags 3608383f,
   scale 192/256). The PC path sign-extends the low colour word before
   converting it to RGB555; preserve that executable quirk. */
static void home_gun_flash_sprite(void){
    int sprite=-1;for(unsigned i=0;i<level->sequences.count;i++){const uint8_t *s=level->sequences.data+i*8;if(tr3_u32(s)==299)sprite=tr3_i16(s+6);}
    if(sprite<0 || (unsigned)sprite>=level->sprites.count)return;
    const uint8_t *s=level->sprites.data+sprite*16;double m[16];glGetDoublev(GL_MODELVIEW_MATRIX,m);
    double x[2]={tr3_i16(s+8)*.75,tr3_i16(s+12)*.75},y[2]={tr3_i16(s+10)*.75,tr3_i16(s+14)*.75};
    double u=(s[2]+.5)/256.,v=(s[3]+.5)/256.,du=(tr3_u16(s+4)+1)/65536.-1/256.,dv=(tr3_u16(s+6)+1)/65536.-1/256.;
    glPushMatrix();glLoadIdentity();glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(s)]);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);glDisable(GL_ALPHA_TEST);glDisable(GL_CULL_FACE);glColor3f(7/31.f,7/31.f,0);
    glBegin(GL_QUADS);for(int i=0;i<4;i++){int a=i==1 || i==2,b=i>=2;glTexCoord2d(u+a*du,v+b*dv);glVertex3d(m[12]+x[a],m[13]-y[b],m[14]);}glEnd();glPopMatrix();glDepthMask(GL_TRUE);glDisable(GL_BLEND);
}
static void home_effects_draw(void){
    if(home_water_sprite<0)return;
    glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glDisable(GL_CULL_FACE);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);
    for(int i=0;i<16;i++){
        Tr3Ripple *r=home_ripples+i;if(!(r->flags&1))continue;int size=r->size*4,c=(r->init?r->init:r->life)>>(r->flags&16?2:1),shade[4]={c,c,c,c};
        double p[4][3]={{r->x-size,r->y,r->z-size},{r->x+size,r->y,r->z-size},{r->x+size,r->y,r->z+size},{r->x-size,r->y,r->z+size}};
        home_water_quad(home_water_sprite+9,p,shade);
    }
    for(int i=0;i<4;i++){
        Tr3Splash *s=home_splashes+i;if(!(s->flags&1))continue;
        for(int ring=0;ring<3;ring++){
            int sprite=ring==2 || (s->flags&(ring?8:4))?4+((visual_tick>>2)&3):8;
            for(int side=0;side<8;side++){
                int next=(side+1)&7,index[4]={side+8,next+8,next,side},a=s->life>>2,b=a-(s->life>>4),shade[4]={a,a,b,b};double p[4][3];
                for(int j=0;j<4;j++){Tr3SplashVertex *v=s->v+ring*16+index[j];p[j][0]=s->x+(v->x>>4);p[j][1]=s->y+v->y;p[j][2]=s->z+(v->z>>4);}
                home_water_quad(home_water_sprite+sprite,p,shade);
            }
        }
    }
    double m[16];glGetDoublev(GL_MODELVIEW_MATRIX,m);glPushMatrix();glLoadIdentity();
    double focal=visual_height/(2*tan(80*PI/360)*.75);
    for(int i=0;i<192;i++){
        Tr3Spark *s=home_sparks+i;if(!s->on || ((s->flags&8) && s->sprite>=level->sprites.count))continue;
        int x=s->x,y=s->y,z=s->z;if(s->flags&64){Tr3Bubble *b=home_bubbles+s->fx;x+=b->x;y+=b->y;z+=b->z;}
        double cx=m[0]*x+m[4]*y+m[8]*z+m[12],cy=m[1]*x+m[5]*y+m[9]*z+m[13],depth=-(m[2]*x+m[6]*y+m[10]*z+m[14]);if(depth<16)continue;
        int quad[8];if(!tr3_spark_quad(s,(int)(visual_width/2+cx*focal/depth),(int)(visual_height/2-cy*focal/depth),(int)depth,(int)focal,visual_width,visual_height,quad))continue;
        int colour=tr3_spark_colour(s,(int)depth);glColor3ub(tr3_gamma[(colour>>7)&248],tr3_gamma[(colour>>2)&248],tr3_gamma[(colour&31)*8]);
        if(!(s->flags&8)){
            if(s->blend!=2 && s->blend!=3)glDisable(GL_BLEND);
            glDisable(GL_TEXTURE_2D);glBegin(GL_QUADS);for(int j=0;j<4;j++)glVertex3d((quad[j*2]-visual_width/2)*depth/focal,(visual_height/2-quad[j*2+1])*depth/focal,-depth);glEnd();glEnable(GL_TEXTURE_2D);glEnable(GL_BLEND);continue;
        }
        const uint8_t *sp=level->sprites.data+s->sprite*16;glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);
        double u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.,du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;
        glBegin(GL_QUADS);for(int j=0;j<4;j++){glTexCoord2d(u+(j==1 || j==2)*du,v+(j>=2)*dv);glVertex3d((quad[j*2]-visual_width/2)*depth/focal,(visual_height/2-quad[j*2+1])*depth/focal,-depth);}glEnd();
    }
    glPopMatrix();
    glDepthMask(GL_TRUE);glDisable(GL_BLEND);
}
