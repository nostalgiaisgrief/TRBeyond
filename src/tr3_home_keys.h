#ifndef TR3_HOME_KEYS_H
#define TR3_HOME_KEYS_H
/* KeyHoleCollision 45c6b0, PuzzleHoleCollision 45c900, bounds 4c79c8.
   Inventory object IDs differ from the world pickup IDs by four. */
static void world_key_denial(Tr3Home *h){
    HomeWorld *w=h->level->home_world;
    if(w->inventory_denial[0]==h->x && w->inventory_denial[1]==h->y && w->inventory_denial[2]==h->z)return;
    w->inventory_denial[0]=h->x;w->inventory_denial[1]=h->y;w->inventory_denial[2]=h->z;
    if(h->sound_count<16)h->sounds[h->sound_count++]=2;
}
static void world_keyholes(Tr3Home *h,unsigned keys){
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled)return;
    for(unsigned i=0;i<w->count;i++){
        Tr3HomeItem *p=w->items+i;
        int puzzle=p->object>=213 && p->object<=216;
        if(!puzzle && !(p->object>=232 && p->object<=235))continue;
        int dx=h->x-p->x,dz=h->z-p->z;
        int x=(dx*sine(p->yaw+16384)-dz*sine(p->yaw))>>14;
        int z=(dz*sine(p->yaw+16384)+dx*sine(p->yaw))>>14;
        if(abs(x)>200 || h->y!=p->y || z<312 || z>512 || abs(h->pitch)>1820 || abs(h->roll)>1820 || abs((int16_t)(h->yaw-p->yaw))>5460)continue;
        if(puzzle && h->state==43 && h->frame==tr3_i16(h->level->animations.data+32*134+16)+80){
            p->object+=4;const uint8_t *m=tr3_model(h->level,p->object);
            if(m){p->animation=tr3_u16(m+16);const uint8_t *a=h->level->animations.data+32*p->animation;p->frame=tr3_i16(a+16);p->state=p->goal=tr3_i16(a+6);}
            p->flags=0x3e00;p->status=1;continue;
        }
        if(h->state!=2 || h->animation!=103 || h->hands_busy || h->gravity || (!(keys&TR3_ACTION) && w->inventory_choice<0))continue;
        if(p->status){world_key_denial(h);continue;}
        if(w->inventory_choice<0){
            int available=0;for(int j=0;j<8;j++)available+=w->inventory[j];
            if(available)w->inventory_request=1;else world_key_denial(h);
            return;
        }
        int choice=w->inventory_choice,expected=p->object-4;w->inventory_choice=-1;
        w->inventory_denial[1]=h->y-1;
        if(choice!=expected || !tr3_home_inventory_count(h,choice)){world_key_denial(h);return;}
        w->inventory[inventory_slot(choice)]--;
        int offset=puzzle?327:362;
        int ax=p->x+((offset*sine(p->yaw))>>14),az=p->z+((offset*sine(p->yaw+16384))>>14);
        Sector destination=actor_sector(h,ax,p->y,az);
        if(abs(destination.floor-h->y)<=256 && abs(destination.ceiling-h->y)>=762){h->x=ax;h->y=p->y;h->z=az;}
        h->yaw=p->yaw;h->pitch=h->roll=0;h->goal=puzzle?43:42;
        for(int tick=0;tick<256 && h->state!=h->goal;tick++)advance(h);
        h->goal=2;h->hands_busy=1;p->status=1;w->inventory_denial[0]=h->x;w->inventory_denial[1]=h->y;w->inventory_denial[2]=h->z;return;
    }
    w->inventory_choice=-1;
}
#endif
