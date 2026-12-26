#ifndef TR3_FLARE_H
#define TR3_FLARE_H
#include <stdint.h>
/* Keep the old 32-bit control flag's save footprint. */
typedef struct {int equipped,status,age,frame;uint16_t control,throw_pending;int mesh,body_frame,pending,lit;} Tr3Flare;
/* Owned EXE 44b940: flare light, including late-life random ordering. */
static int tr3_flare_light(uint32_t *seed,const int point[3],int age,int out[7]){
    memset(out,0,7*sizeof *out);if(age>=900)return 0;
    int r=tr3_nav_random(seed),lit=1;
    out[0]=point[0]+((r&15)<<3);out[1]=point[1]+((r>>1)&120);out[2]=point[2]+((r>>5)&120);
    if(age<4){out[4]=(r&3)+age*2+20;out[5]=((r>>4)&3)+age+4;out[6]=((r>>8)&3)+age*2;out[3]=(r&3)+age*4+4;if(out[3]>16)out[3]-=(r>>12)&3;}
    else if(age<16){out[6]=((r>>8)&3)+(age>>1)+2;out[5]=((r>>4)&3)+(age>>1)+8;out[4]=(r&7)+(age>>1)+16;out[3]=(r&1)+age+2;}
    else if(age<810 || (age<876 && r>8192)){out[6]=((r>>8)&7)+((r>>8)&4);out[5]=((r>>4)&3)+16;out[4]=(r&7)+24;out[3]=16;}
    else if(age<876){out[6]=tr3_nav_random(seed)&15;out[5]=(tr3_nav_random(seed)&7)+8;out[4]=(tr3_nav_random(seed)&7)+24;out[3]=(tr3_nav_random(seed)&6)+8;lit=0;}
    else{out[6]=tr3_nav_random(seed)&3;out[5]=(tr3_nav_random(seed)&7)+8;out[4]=(tr3_nav_random(seed)&7)+24;out[3]=16-((age-876)>>1);lit=r&1;}
    return lit;
}
static int tr3_flare_animation(int base,int frame){return base+(frame<1?0:frame<33?1:frame<72?2:frame<95?3:4);}
#endif
