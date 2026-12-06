#ifndef TR3_HOME_PICKUPS_H
#define TR3_HOME_PICKUPS_H
static int inventory_slot(int object){return object>=228 && object<=231?object-228:object>=209 && object<=212?object-209+4:-1;}
int tr3_home_inventory_count(const Tr3Home *h,int object){
    if(object==146)return 1;
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled)return 0;
    if(object==241 || object==240 || object==242 || object==243)return w->campaign_level==19?((w->tony.artefact>>(object-240))&1):w->tony.artefact;
    if(object>=186 && object<=192)return w->arsenal.owned[object-186];
    if(object>=194 && object<=200)return w->arsenal.boxes[object-194];
    if(object==201)return w->small_medipacks;if(object==202)return w->large_medipacks;if(object==204)return w->save_crystals;
    if(object==185)return w->pistols_owned;if(object==203)return w->flare_count;
    int slot=inventory_slot(object);return slot>=0?w->inventory[slot]:0;
}
int tr3_home_inventory_select(Tr3Home *h,int object){
    HomeWorld *w=h->level->home_world;if(!w || !tr3_home_inventory_count(h,object))return 0;
    if(object==201 || object==202){
        if(tr3_medipack_use(&h->health,&h->poison,object==202)){
            w->statistics.medipacks+=(object==202?2:1);
            if(object==201)w->small_medipacks--;else w->large_medipacks--;
            home_sound_emit(h,116,2);
        }
        return 1;
    }
    w->inventory_request=0;
    if(object==203)w->inventory_keys|=TR3_FLARE;else if(object==185 || object==186 || object==187 || object==188 || object==189 || object==190 || object==191 || object==192){int type=object==187?2:object==188?3:object==190?5:object==191?6:object==189?8:object==192?7:object==186?4:1;if(tr3_home_gun_type(h)!=type || w->pistols.status!=4)w->gun_request=type;}else if(inventory_slot(object)>=0)w->inventory_choice=object;
    return 1;
}
int tr3_home_inventory_requested(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w && w->enabled?w->inventory_request:0;}
void tr3_home_inventory_cancel(Tr3Home *h){HomeWorld *w=h->level->home_world;if(w){w->inventory_request=0;w->inventory_choice=-1;}}
static int world_collectible(int object){return object==243 || object==242 || object==241 || object==240 || object==164 || object==165 || object==166 || object==167 || object==160 || object==161 || object==162 || object==163 || (object>=169 && object<=175) || object==176 || object==177 || object==178 || object==179 || (object>=224 && object<=227) || (object>=205 && object<=208);}
static void world_collect(HomeWorld *w,Tr3HomeItem *p){
    if(p->object==161 || p->object==162 || p->object==163 || p->object==164 || p->object==165 || p->object==166 || p->object==167 || (p->object>=169 && p->object<=175)){
        int object=p->object;tr3_ammo_pickup(&w->arsenal,object);
        if(object==161 || object==162 || object==163 || object==164 || object==165 || object==166 || object==167)for(unsigned i=0;i<w->count;i++)if(w->items[i].object==object)w->items[i].object=object+8;
    }
    else if(p->object==241 || p->object==240 || p->object==242 || p->object==243){if(w->campaign_level==19)w->tony.artefact|=1<<(p->object-240);else{w->tony.artefact=1;w->completed=1;}}
    else if(p->object==160)w->pistols_owned=1;
    else if(p->object==176)w->small_medipacks++;
    else if(p->object==177)w->large_medipacks++;
    else if(p->object==178)w->flare_count+=8;
    else {int slot=inventory_slot(p->object+4);if(slot>=0)w->inventory[slot]++;}
    p->status=3;world_deactivate(w,p);
}
/* MoveLaraPosition 41f430 / Move3DPosTo3DPos 41f5c0. */
static int pickup_swim_align(Tr3Home *h,const Tr3HomeItem *p){
    int pitch=-4550,s=sine(pitch),c=sine(pitch+16384);
    int yy=(-200*c+350*s)>>14,zz=(-200*s-350*c)>>14;
    int x=p->x+((zz*sine(h->yaw))>>14),y=p->y+yy,z=p->z+((zz*sine(h->yaw+16384))>>14);
    int dx=x-h->x,dy=y-h->y,dz=z-h->z,distance=(int)sqrt((double)dx*dx+(double)dy*dy+(double)dz*dz);
    if(p->object==179){if(abs(actor_sector(h,x,y,z).floor-h->y)>512)return 0;if(distance<128)return 1;}
    if(distance<=16){h->x=x;h->y=y;h->z=z;}else{h->x+=dx*16/distance;h->y+=dy*16/distance;h->z+=dz*16/distance;}
    int delta=(int16_t)(pitch-h->pitch);h->pitch=(int16_t)(h->pitch+(delta>364?364:delta< -364?-364:delta));
    delta=(int16_t)-h->roll;h->roll=(int16_t)(h->roll+(delta>364?364:delta< -364?-364:delta));
    return h->x==x && h->y==y && h->z==z && h->pitch==pitch && !h->roll;
}
static void world_pickup_underwater(Tr3Home *h,Tr3HomeItem *p,unsigned keys){
    HomeWorld *w=h->level->home_world;int dx=h->x-p->x,dy=h->y-p->y,dz=h->z-p->z;
    int x=(dx*sine(h->yaw+16384)-dz*sine(h->yaw))>>14,zz=(dz*sine(h->yaw+16384)+dx*sine(h->yaw))>>14;
    int y=(dy*sine(-4550+16384)+zz*sine(-4550))>>14,z=(zz*sine(-4550+16384)-dy*sine(-4550))>>14;
    if(abs(x)>512 || abs(y)>512 || abs(z)>512 || abs((int16_t)(h->pitch+4550))>8190 || abs(h->roll)>8190)return;
    if(h->state==39 && p->object!=179 && h->frame==tr3_i16(h->level->animations.data+32*130+16)+18){
        world_collect(w,p);return;
    }
    if(h->state==67 && p->object==179 && !w->flare.equipped && h->frame==tr3_i16(h->level->animations.data+32*206+16)+20){
        w->flare=(Tr3Flare){.equipped=1,.status=5,.age=p->age,.mesh=1};h->hands_busy=5;p->status=3;world_deactivate(w,p);return;
    }
    if(!(keys&TR3_ACTION) || h->state!=13 || h->hands_busy || (p->object==179 && w->flare.equipped) || !pickup_swim_align(h,p))return;
    if(p->object==179){h->fall=0;set_anim(h,206,-1);h->state=67;}
    else{h->goal=39;for(int tick=0;tick<256 && h->state!=39;tick++)advance(h);}
    h->goal=13;
}
/* Ground pickup branch 45be6c..45c145: pistols, flare boxes and loose flares. */
static void world_pickups(Tr3Home *h,unsigned keys){
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled || (h->water && h->water!=4 && h->water!=1))return;
    for(unsigned i=0;i<w->count;i++){
        Tr3HomeItem *p=w->items+i;if(p->room==255 || p->status>=2 || !world_collectible(p->object))continue;
        if(h->water==1){world_pickup_underwater(h,p,keys);continue;}
        int dx=h->x-p->x,dz=h->z-p->z,dy=h->y-p->y;if(abs(dx)>512 || abs(dz)>512 || dy< -100 || dy>100 || abs(h->pitch)>1820 || h->roll)continue;
        int x=(dx*sine(h->yaw+16384)-dz*sine(h->yaw))>>14,z=(dz*sine(h->yaw+16384)+dx*sine(h->yaw))>>14;
        if(x< -256 || x>256 || z< -256 || z>256)continue;
        if(h->state==39){
            int frame=h->frame;
            if(p->object!=179 && (frame==tr3_i16(h->level->animations.data+32*135+16)+42 || frame==tr3_i16(h->level->animations.data+32*291+16)+22 || frame==tr3_i16(h->level->animations.data+32*291+16)+20)){world_collect(w,p);}
            continue;
        }
        if(h->state==67){
            if(p->object==179 && !w->flare.equipped && (h->frame==tr3_i16(h->level->animations.data+32*204+16)+58 || h->frame==tr3_i16(h->level->animations.data+32*312+16)+22)){
                w->flare=(Tr3Flare){.equipped=1,.status=5,.age=p->age,.frame=93,.mesh=1};p->status=3;world_deactivate(w,p);h->hands_busy=5;
            }
            continue;
        }
        if(!(keys&TR3_ACTION))continue;
        /* 45c052 requests crouch from crawl before checking gravity/hands.
           Crawling itself occupies Lara's hands until this transition ends. */
        if(h->state==80){h->goal=71;continue;}
        if(h->gravity || h->hands_busy)continue;
        if(!((h->state==2 && h->animation==103) || (h->state==71 && h->animation==222)))continue;
        if(p->object==179){
            if(w->flare.equipped)continue;
            int crouched=h->state==71;h->goal=67;
            for(int tick=0;tick<256 && h->state!=67;tick++)advance(h);
            h->goal=crouched?71:2;h->hands_busy=1;return;
        }
        /* AlignLaraPosition 41f2f0 changes orientation, but only accepts
           translation when the destination has standing clearance. The
           low pistol alcove deliberately rejects that translation. */
        int ax=p->x-((100*sine(h->yaw))>>14),az=p->z-((100*sine(h->yaw+16384))>>14);
        Sector destination=actor_sector(h,ax,p->y,az);
        if(abs(destination.floor-h->y)<=256 && abs(destination.ceiling-h->y)>=762){h->x=ax;h->y=p->y;h->z=az;}
        h->pitch=h->roll=0;
        int crouched=h->state==71;h->goal=39;advance(h);h->goal=crouched?71:2;h->hands_busy=1;return;
    }
}
#endif
