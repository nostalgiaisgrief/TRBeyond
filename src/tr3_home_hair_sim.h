#include "tr3_hair.h"
static Tr3Hair home_hair;
static void home_hair_update(void){
    uint32_t *random=tr3_home_sound_random(&home);int ready=home_hair.ready;
    home_hair.random=*random;tr3_hair_update(&home_hair,&home);
    if(ready)*random=home_hair.random;else home_hair.random=*random;
}
