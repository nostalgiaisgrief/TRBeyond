/* HairControl 433810 and DrawHair 4342e0, TR3 PC. Simulation at 30 Hz. */
#ifndef TR3_HAIR_H
#define TR3_HAIR_H
#include "../render/tr3_visual_tables.h"
typedef struct {int p[7][3],v[7][3],pitch[7],yaw[7],wind,wind_angle,wind_target,ready;uint32_t random;} Tr3Hair;
static int tr3_hair_angle(int z,int x){
    if(!z && !x)return 0;unsigned octant=0;if(z<0){octant+=4;z=-z;}if(x<0){octant+=2;x=-x;}if(x>z){int t=x;x=z;z=t;octant++;}
    int angle=tr3_visual_atan[(int64_t)x*2048/z]+tr3_visual_octant[octant];return angle<0?-angle:angle;
}
static int tr3_hair_random(Tr3Hair *h){h->random=h->random*0x41c64e6du+12345;return (h->random>>10)&32767;}
static int tr3_hair_sin(int angle){unsigned a=(unsigned)angle&65535,phase=a&32767;if(phase>16384)phase=32768-phase;int value=tr3_visual_sine14[phase>>4];return a>=32768?-value:value;}
static void tr3_hair_link(Tr3Hair *h,int i,const int bone[3]){
    int yaw=h->yaw[i-1],pitch=h->pitch[i-1];
    int sy=tr3_hair_sin(yaw),cy=tr3_hair_sin(yaw+16384),sx=tr3_hair_sin(pitch),cx=tr3_hair_sin(pitch+16384);
    int r[3][3]={{cy,(sy*sx)>>14,(sy*cx)>>14},{0,cx,-sx},{-sy,(cy*sx)>>14,(cy*cx)>>14}};
    for(int a=0;a<3;a++)h->p[i][a]=h->p[i-1][a]+(int)(((int64_t)r[a][0]*bone[0]+(int64_t)r[a][1]*bone[1]+(int64_t)r[a][2]*bone[2])>>14);
}
static void tr3_hair_wind(Tr3Hair *h,int out[2]){
    h->wind+=(tr3_hair_random(h)&7)-3;if(h->wind<=-2)h->wind++;else if(h->wind>=9)h->wind--;
    h->wind_target=(h->wind_target+(tr3_hair_random(h)&63)*2-64)&8190;
    if(h->wind_target<1024)h->wind_target=2048-h->wind_target;else if(h->wind_target>3072)h->wind_target=6144-h->wind_target;
    h->wind_angle=(h->wind_angle+((h->wind_target-h->wind_angle)>>3))&8190;
    out[0]=(tr3_visual_trig[h->wind_angle]*h->wind)>>12;out[1]=(tr3_visual_trig[h->wind_angle+1]*h->wind)>>12;
}
static void tr3_hair_segment(Tr3Hair *h,int i,const int bone[3],const int spheres[5][4],int water,int surface,int floor,int windy,const int wind[2]){
    int old[3];memcpy(old,h->p[i],sizeof old);memcpy(h->v[0],old,sizeof old);for(int a=0;a<3;a++)h->p[i][a]+=h->v[i][a]*3/4;
    if(!water && windy){h->p[i][0]+=wind[0];h->p[i][2]+=wind[1];}
    if(water==0){h->p[i][1]+=10;if(surface!=-32512 && h->p[i][1]>surface)h->p[i][1]=surface;else if(h->p[i][1]>floor){h->p[i][0]=old[0];h->p[i][2]=old[2];}}
    else if(water==1 || water==2 || water==4){if(h->p[i][1]<surface)h->p[i][1]=surface;else if(h->p[i][1]>floor)h->p[i][1]=floor;}
    for(int s=0;s<5;s++){
        int d[3],square=0;for(int a=0;a<3;a++){d[a]=h->p[i][a]-spheres[s][a];square+=d[a]*d[a];}
        int radius=spheres[s][3];if(square<radius*radius){int distance=(int)sqrt(square);if(!distance)distance=1;for(int a=0;a<3;a++)h->p[i][a]=spheres[s][a]+d[a]*radius/distance;}
    }
    int dx=h->p[i][0]-h->p[i-1][0],dy=h->p[i][1]-h->p[i-1][1],dz=h->p[i][2]-h->p[i-1][2];
    h->yaw[i-1]=(int16_t)tr3_hair_angle(dz,dx);h->pitch[i-1]=(int16_t)-tr3_hair_angle((int)sqrt((double)dx*dx+(double)dz*dz),dy);
    tr3_hair_link(h,i,bone);for(int a=0;a<3;a++)h->v[i][a]=h->p[i][a]-old[a];
}
static void tr3_hair_point(const int joint[12],int x,int y,int z,int out[3]){
    for(int a=0;a<3;a++)out[a]=(int)(((int64_t)joint[a*4]*x+(int64_t)joint[a*4+1]*y+(int64_t)joint[a*4+2]*z+joint[a*4+3])>>14);
}
static void tr3_hair_update(Tr3Hair *hair,const Tr3Home *actor){
    Tr3Level *level=actor->level;
    const uint8_t *model=tr3_model(level,2),*skin=tr3_model(level,315);if(!model || !skin)return;
    int joints[5]={0,7,14,8,11},spheres[5][4],head[12],bone[6][3];
    for(int i=0;i<5;i++){
        int matrix[12];tr3_home_visual_joint(actor,joints[i],1,matrix);if(i==2)memcpy(head,matrix,sizeof head);
        /* The original uses the right upper-arm sphere dimensions on both arms. */
        unsigned mesh=tr3_u16(skin+6)+(i==4?8:joints[i]);const uint8_t *p=level->mesh_data.data+tr3_u32(level->mesh_offsets.data+mesh*4);
        tr3_hair_point(matrix,tr3_i16(p),tr3_i16(p+2),tr3_i16(p+4),spheres[i]);spheres[i][3]=tr3_i16(p+6);if(i>=3)spheres[i][3]=spheres[i][3]*3/2;
    }
    for(int i=0;i<6;i++){const uint8_t *b=level->trees.data+4*tr3_u32(model+8)+i*16;for(int a=0;a<3;a++)bone[i][a]=tr3_i32(b+4+a*4);}
    tr3_hair_point(head,0,-23,-55,hair->p[0]);
    if(!hair->ready){
        for(int i=0;i<7;i++)hair->pitch[i]=-16384;
        for(int i=1;i<7;i++)tr3_hair_link(hair,i,bone[i-1]);
        hair->wind_angle=hair->wind_target=2048;hair->random=0xD371F947;hair->ready=1;return;
    }
    int wind[2];tr3_hair_wind(hair,wind);
    Tr3Home sample=*actor;const uint8_t *a=level->animations.data+actor->animation*32,*frame=tr3_home_frame(actor);
    int rate=a[4],fraction=rate?(actor->frame-tr3_u16(a+16))%rate:0;if(fraction>rate/2)frame+=a[5]*2;
    sample.x+=(tr3_i16(frame)+tr3_i16(frame+2))/2;sample.y+=(tr3_i16(frame+4)+tr3_i16(frame+6))/2;sample.z+=(tr3_i16(frame+8)+tr3_i16(frame+10))/2;
    int surface=tr3_home_water_height(&sample);sample=*actor;
    for(int i=1;i<7;i++){
        int *p=hair->p[i],floor=tr3_home_floor(&sample,p[0],p[1],p[2]),room=tr3_home_visual_room(&sample,p[0],p[1],p[2]);
        if(room>=0)sample.room=room;
        int windy=room>=0 && (level->rooms[room].flags&32);
        tr3_hair_segment(hair,i,bone[i==6?4:i-1],spheres,actor->water,surface,floor,windy,wind);
    }
}
#endif
