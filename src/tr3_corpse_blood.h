/* Owned room-item pass 4252d1: six guaranteed bursts plus random extras. */
#ifndef TR3_CORPSE_BLOOD_H
#define TR3_CORPSE_BLOOD_H
#include <stdint.h>
static int tr3_corpse_blood_step(int *age,uint32_t *seed,int *yaw){
 if(*age<=0 || *age>=32)return 0;
 int n=++*age;
 if(n!=2 && n!=5 && n!=11 && n!=20 && n!=27 && n!=32){*seed=*seed*0x41c64e6du+12345u;if(((*seed>>10)&32767)&7)return 0;}
 *seed=*seed*0x41c64e6du+12345u;*yaw=(int16_t)(((*seed>>10)&32767)*2);return 1;
}
#endif
