/* Security gun controller decisions 410953..410a90. */
typedef struct {int state,goal,latch,alert,ai,targetable,frame,angle,yaw,pitch,fire;} Tr3SecurityGun;
static void tr3_security_gun_decide(Tr3SecurityGun *g){
 if(g->state==1){if(g->targetable && !g->latch)g->goal=0;else if(g->latch){if(g->ai==8){g->latch=1;g->goal=0;}else{g->latch=0;g->alert=0;}}}
 else if(!g->state){if(!g->targetable)g->goal=1;else if(!g->frame){g->latch=1;g->fire=1;}}
 int delta=(int16_t)(g->angle-g->yaw);g->yaw=(int16_t)(g->yaw+(delta>1820?1820:delta< -1820?-1820:delta));
}
