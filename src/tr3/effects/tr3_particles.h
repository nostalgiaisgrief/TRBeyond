/* Owned PC: bubble controller 42e750, creation 42e4f0/42dab0;
   particle aging 42a0d0. Records retain the original byte layout. */
typedef struct {
    int x,y,z;
    int16_t pitch,yaw,roll,room,object,next,active,speed,fall,frame,shade,flags,counter,flag;
} Tr3Bubble;
#include "tr3_spark_type.h"
static void tr3_spark_tick_extra(Tr3Spark *s,const int wind[2],int explosion_sprite,void (*spawn)(void *,Tr3Spark *),void *user){
    if(!s->on)return;
    if(!(s->flags&1024) || s->start_life>16)--s->start_life;
    if(!s->start_life){s->on=0;return;}
    int age=s->life-s->start_life,t;
    uint8_t *start=&s->sr,*end=&s->dr,*colour=&s->r;
    if(age<s->fade){t=(age<<16)/s->fade;for(int i=0;i<3;i++)colour[i]=(uint8_t)(start[i]+(((int)end[i]-start[i])*t>>16));}
    else if(s->start_life<s->fade_black){t=65536+((s->start_life-s->fade_black)*65536)/s->fade_black;for(int i=0;i<3;i++)colour[i]=(uint8_t)(end[i]*t>>16);}
    else memcpy(colour,end,3);
    if(s->start_life==s->fade_black && (s->flags&2048)){s->dw>>=2;s->dh>>=2;}
    if(s->flags&16)s->rotation=(s->rotation+s->rotation_speed)&4095;
    if(s->flags&512){int brightest=s->r;if(s->g>brightest)brightest=s->g;if(s->b>brightest)brightest=s->b;s->sprite=(uint8_t)(explosion_sprite+(brightest<16?3:brightest<64?2:brightest<96?1:0));}
    if(spawn && (s->extras&7) && age==(s->extras>>3)){spawn(user,s);s->extras=0;}
    t=(age<<16)/s->life;
    s->vy+=s->gravity;
    if(s->max_y && ((s->vy<0 && s->vy<s->max_y*32) || (s->vy>0 && s->vy>s->max_y*32)))s->vy=s->max_y*32;
    if(s->friction&15){s->vx-=s->vx>>(s->friction&15);s->vz-=s->vz>>(s->friction&15);}
    if(s->friction&240)s->vy-=s->vy>>(s->friction>>4);
    s->x+=s->vx>>5;s->y+=s->vy>>5;s->z+=s->vz>>5;
    if(s->flags&256){s->x+=wind[0]>>1;s->z+=wind[1]>>1;}
    s->width=(uint8_t)(s->sw+(((int)s->dw-s->sw)*t>>16));s->height=(uint8_t)(s->sh+(((int)s->dh-s->sh)*t>>16));
}
static inline void tr3_spark_tick(Tr3Spark *s,const int wind[2],int explosion_sprite){tr3_spark_tick_extra(s,wind,explosion_sprite,NULL,NULL);}
static int tr3_bubble_tick(Tr3Bubble *b,const Tr3Home *actor,Tr3Ripple *ripples,Tr3Hair *rng){
    b->yaw+=1638;b->pitch+=2366;b->speed+=b->counter;
    int x=b->x+((3*tr3_hair_sin(b->yaw))>>14),y=b->y-(b->speed>>8),z=b->z+(tr3_hair_sin(b->pitch+16384)>>14);
    Tr3Home h=*actor;h.room=b->room;
    if(y>tr3_home_floor(&h,x,y,z))return 0;
    int room=tr3_home_visual_room(&h,x,y,z);if(room<0)return 0;
    if(h.level->rooms[room].flags&1){
        int ceiling=tr3_home_ceiling(&h,x,y,z);if(ceiling==-32512 || y<=ceiling)return 0;
        b->x=x;b->y=y;b->z=z;b->room=(int16_t)room;return 1;
    }
    tr3_ripple_create(ripples,rng,b->x,h.level->rooms[b->room].top,b->z,-2-(tr3_hair_random(rng)&1),1);return 0;
}
static void tr3_bubble_spark(Tr3Spark *s,Tr3Hair *rng,int size,int range,int fx,int sprite){
    memset(s,0,sizeof *s);s->on=1;s->dr=s->dg=s->db=144;s->fade=4;s->fade_black=2;s->life=s->start_life=128;s->blend=2;s->dynamic=255;s->flags=0x44a;s->fx=(uint8_t)fx;s->sprite=(uint8_t)sprite;
    size+=tr3_hair_random(rng)%range;s->sw=s->sh=s->width=s->height=(uint8_t)size;s->dw=s->dh=(uint8_t)(size*8);
}
static int tr3_spark_quad(const Tr3Spark *s,int x,int y,int z,int focal,int width,int height,int out[8]){
    int w=s->width,h=s->height;
    if(!(s->flags&8)){
        if(s->flags&2){w=focal*(w<<s->scalar)/(z?z:1);h=focal*(h<<s->scalar)/(z?z:1);w=w>s->width*4?s->width*4:w<1?1:w;h=h>s->height*4?s->height*4:h<1?1:h;}
        if(z<16 || z>20480 || x+(w>>1)<0 || x-(w>>1)>width || y+(h>>1)<0 || y-(h>>1)>height)return 0;
        x-=w>>1;y-=h>>1;int q[]={x,y,x+w,y,x+w,y+h,x,y+h};memcpy(out,q,sizeof q);return 1;
    }
    if(s->flags&2){
        int limitw=w<<s->scalar,limith=h<<s->scalar,min=(s->flags&4096) && !s->pad[0]?2:4;
        w=focal*limitw/(z?z:1);h=focal*limith/(z?z:1);
        w=w>limitw?limitw:w<min?min:w;h=h>limith?limith:h<min?min:h;
    }
    if(z<16 || z>20480 || x+(w>>1)<0 || x-(w>>1)>width || y+(h>>1)<0 || y-(h>>1)>height)return 0;
    int xx[4]={-(w>>1),w>>1,w>>1,-(w>>1)},yy[4]={-(h>>1),-(h>>1),h>>1,h>>1};
    if(s->flags&16){
        xx[0]=xx[3]=(-w)>>1;yy[0]=yy[1]=(-h)>>1;
        int sn=tr3_visual_trig[s->rotation*2],cs=tr3_visual_trig[s->rotation*2+1];
        for(int i=0;i<4;i++){out[i*2]=x+((sn*xx[i])>>12)-((cs*yy[i])>>12);out[i*2+1]=y+((cs*xx[i])>>12)+((sn*yy[i])>>12);}
    }else for(int i=0;i<4;i++){out[i*2]=x+xx[i];out[i*2+1]=y+yy[i];}
    return 1;
}
static int tr3_spark_colour(const Tr3Spark *s,int z){
    int r=s->r>>3,g=s->g>>3,b=s->b>>3;
    if(z>12288){int fade=2048-((z-12288)>>2);r=s->r*fade>>14;g=s->g*fade>>14;b=s->b*fade>>14;if(r<0)r=0;if(g<0)g=0;if(b<0)b=0;}
    return (r<<10)|(g<<5)|b;
}
