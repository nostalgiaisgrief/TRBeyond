/* SwitchCollision2 45c400; bounds 4c79a0 and approach offset 4c79b8. */
static void world_water_switch(Tr3Home *h,Tr3HomeItem *p,unsigned keys){
 HomeWorld *w=h->level->home_world;if(!(keys&TR3_ACTION) || p->status || h->water!=1 || h->hands_busy || w->pistols.status || w->flare.equipped || h->state!=13)return;
 if(p->state!=0 && p->state!=1)return;
 int dx=h->x-p->x,dz=h->z-p->z,s=sine(p->yaw),c=sine(p->yaw+16384);
 int x=(dx*c-dz*s)>>14,z=(dz*c+dx*s)>>14,y=h->y-p->y;
 if(x< -1024 || x>1024 || y< -1024 || y>1024 || z< -1024 || z>512 || abs((int16_t)(h->yaw-p->yaw))>14560 || abs((int16_t)h->pitch)>14560 || abs((int16_t)h->roll)>14560)return;
 int tx=p->x+((108*s)>>14),ty=p->y,tz=p->z+((108*c)>>14);
 dx=tx-h->x;int dy=ty-h->y;dz=tz-h->z;int distance=(int)sqrt((double)dx*dx+(double)dy*dy+(double)dz*dz);
 if(distance<=16){h->x=tx;h->y=ty;h->z=tz;}else{h->x+=dx*16/distance;h->y+=dy*16/distance;h->z+=dz*16/distance;}
 int *angles[]={&h->pitch,&h->yaw,&h->roll},targets[]={0,p->yaw,0};
 for(int i=0;i<3;i++){int delta=(int16_t)(targets[i]-*angles[i]);*angles[i]=(int16_t)(*angles[i]+(delta>364?364:delta< -364?-364:delta));}
 if(h->x!=tx || h->y!=ty || h->z!=tz || h->pitch || h->yaw!=p->yaw || h->roll)return;
 h->fall=0;h->goal=40;for(int i=0;i<600 && h->state!=40;i++)advance(h);if(h->state!=40)return;
 h->goal=13;h->hands_busy=1;p->status=1;p->goal=p->state==1?0:1;world_activate(w,p);world_animate(h->level,p);
}
static void world_water_switches(Tr3Home *h,unsigned keys){HomeWorld *w=h->level->home_world;if(!w || !w->enabled)return;for(unsigned i=0;i<w->count;i++)if(w->items[i].object==130)world_water_switch(h,w->items+i,keys);}
