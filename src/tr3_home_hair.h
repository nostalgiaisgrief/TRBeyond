#include "tr3_hair.h"
static Tr3Hair home_hair;
static void home_hair_update(void){tr3_hair_update(&home_hair,&home);}
static void home_hair_draw(void){
    const uint8_t *model=tr3_model(level,2);if(!model || !home_hair.ready)return;
    for(int i=0;i<6;i++){
        glPushMatrix();glTranslated(home_hair.p[i][0],home_hair.p[i][1],home_hair.p[i][2]);
        glRotated(home_hair.yaw[i]*360./65536,0,1,0);glRotated(home_hair.pitch[i]*360./65536,1,0,0);draw_mesh(tr3_u16(model+6)+i);glPopMatrix();
    }
}
