#ifndef TR3_HOME_CREATURE_H
#define TR3_HOME_CREATURE_H
/* CreatureAIInfo 41473c..414779: this is a two-click vertical test.
   Individual attack contact windows may impose additional, narrower limits. */
static int creature_bite(int ahead,int health,int y,int enemy_y){
    return ahead && health>0 && abs(enemy_y-y)<=512;
}
/* CreatureAIInfo 4144f1: lead the enemy by fourteen ticks, then subtract
   this creature's authored forward pivot before measuring angle/distance. */
static int creature_ai_delta(int delta,int speed,int move,int yaw,int pivot){
    return delta+((14*speed*sine(move))>>14)-((pivot*sine(yaw))>>14);
}
/* AlertAllGuards 4169c0: only active actors of this exact object type in
   the five occupied LOT slots. Non-LOT actors and other species stay asleep. */
static void creature_alert_same_type(HomeWorld *w,int object){
    for(int i=0;i<5;i++){
        int slot=w->lot_slots[i]-1;if(slot<0)continue;
        HomeCreature *c=w->creatures+slot;Tr3HomeItem *p=w->items+c->index;
        if(p->object==object && p->status==1)c->alerted=1;
    }
}
static int creature_box(const Tr3Level *l,int room,int x,int z){
    const uint8_t *s=world_sector(l,room,x,z);return s && !world_closed(l,s)?(tr3_u16(s+2)>>4)&2047:2047;
}
static Sector creature_sector(const Tr3Home *h,int *room,int x,int y,int z){Tr3Home probe=*h;probe.room=*room;Sector s=actor_sector(&probe,x,y,z);if(s.room>=0)*room=s.room;return s;}
static void creature_enable(Tr3Home *h,HomeCreature *c){
    Tr3Level *l=h->level;Tr3HomeItem *p=((HomeWorld *)l->home_world)->items+c->index;
    c->lot=(Tr3Lot){.head=2047,.tail=2047,.block=0x4000,.step=256,.drop=-512,.target=2047,.required=2047};c->mood=0;c->max_turn=182;c->flags=0;
    /* InitialiseSlot 4532d9: monkey navigation uses the four-click zone. */
    if(p->object==71 || p->object==35 || (p->object==65 || (p->object==62 || p->object==60))){c->lot.step=1024;c->lot.drop=-1024;}
    if(p->object==57){c->lot.step=1024;c->lot.drop=-768;}
    if(p->object==25 || p->object==70 || p->object==287)c->lot.block=0x8000;
    if(p->object==44 || p->object==27 || p->object==29 || (p->object==25 || p->object==32 || p->object==26)){c->lot.step=20480;c->lot.drop=-20480;c->lot.fly=16;}
    p->box=creature_box(l,p->room,p->x,p->z);
    if(p->object==69 || p->object==34){c->enabled=1;return;} /* 453740: no navigation-node list. */
    int zone[2]={tr3_nav_zone(l,&c->lot,0,p->box),tr3_nav_zone(l,&c->lot,1,p->box)};
    memset(c->nodes,0,(l->boxes.count+1)*sizeof *c->nodes);
    for(unsigned i=0;i<l->boxes.count;i++){
        c->nodes[i].exit=c->nodes[i].next=2047;
        if(tr3_nav_zone(l,&c->lot,0,(int)i)==zone[0] || tr3_nav_zone(l,&c->lot,1,(int)i)==zone[1])c->nodes[c->lot.zone_count++].zone_box=(int16_t)i;
    }
    c->enabled=1;
}
/* EnableBaddieAI 453000: five LOT slots, replacing only a creature farther
   from the camera. Storage remains per actor; slot order controls ties. */
static int creature_enable_jungle(Tr3Home *h,HomeCreature *c,int force){
    HomeWorld *w=h->level->home_world;if(c->enabled)return 1;
    int slot=-1,count=(w->items[c->index].object==69 || w->items[c->index].object==34)?12:5;int *slots=count==12?w->nonlot_slots:w->lot_slots;
    for(int i=0;i<count;i++){
        int n=slots[i]-1;
        if(n<0 || !w->creatures[n].enabled){slot=i;break;}
    }
    if(slot<0){
        Tr3HomeItem *p=w->items+c->index;
        int x=(p->x-h->eye[0])>>8,y=(p->y-h->eye[1])>>8,z=(p->z-h->eye[2])>>8;
        int distance=force?0:x*x+y*y+z*z;
        for(int i=0;i<count;i++){
            p=w->items+w->creatures[slots[i]-1].index;
            x=(p->x-h->eye[0])>>8;y=(p->y-h->eye[1])>>8;z=(p->z-h->eye[2])>>8;
            int d=x*x+y*y+z*z;if(d>distance){distance=d;slot=i;}
        }
        if(slot<0)return 0;
        HomeCreature *old=w->creatures+slots[slot]-1;
        old->enabled=0;w->items[old->index].status=3;
    }
    slots[slot]=(int)(c-w->creatures)+1;
    c->hurt=c->alerted=c->reached=c->patrol=c->head=0;c->enemy=w->items[c->index].object==288?-2:-1;
    memset(c->target,0,sizeof c->target);creature_enable(h,c);return 1;
}
static void world_activate_enemy(Tr3Home *h,Tr3HomeItem *p){
    HomeWorld *w=h->level->home_world;int status=p->status;
    if(p->active)return;
    world_activate(w,p);
    if(p->object!=49 && p->object!=40 && p->object!=44 && p->object!=45 && p->object!=42 && p->object!=46 && p->object!=50 && p->object!=56 && p->object!=39 && p->object!=61 && p->object!=64 && p->object!=58 && p->object!=51 && p->object!=63 && p->object!=53 && p->object!=65 && p->object!=62 && p->object!=60 && p->object!=57 && p->object!=22 && p->object!=41 && p->object!=23 && p->object!=27 && p->object!=20 && p->object!=21 && p->object!=25 && p->object!=32 && p->object!=35 && p->object!=36 && p->object!=34 && p->object!=288 && p->object!=37 && p->object!=287 && p->object!=28 && p->object!=73 && p->object!=29 && p->object!=71 && p->object!=70 && p->object!=69)return;
    for(int i=2;i<HOME_CREATURES;i++)if(w->creatures[i].index==p-w->items){
        p->status=creature_enable_jungle(h,w->creatures+i,status==0)?1:3;return;
    }
}
static int creature_bad_floor(const Tr3Home *h,const Tr3Lot *lot,int x,int y,int z,int height,int nextheight,int room){
    creature_sector(h,&room,x,y,z);int box=creature_box(h->level,room,x,z);if((unsigned)box>=h->level->boxes.count)return 1;
    const uint8_t *b=h->level->boxes.data+8*box;if(tr3_u16(b+6)&lot->block)return 1;
    int floor=tr3_i16(b+4),delta=height-floor;
    return delta>lot->step || delta<lot->drop || (delta< -lot->step && floor>nextheight) || (lot->fly && y>floor+lot->fly);
}
static int creature_frame_top(const Tr3Level *l,const Tr3HomeItem *p){
    /* CreatureAnimation calls GetBoundsAccurate (429e50), interpolating
       the ceiling bound instead of choosing the nearest mesh frame. */
    const uint8_t *a=l->animations.data+32*p->animation;int rate=a[4]?a[4]:1,frame=p->frame-tr3_i16(a+16),sample=frame/rate,fraction=frame%rate;
    unsigned at=tr3_u32(a)+(unsigned)sample*a[5]*2;if(at+6>l->frames.count*2)return 0;
    int top=tr3_i16(l->frames.data+at+4),remaining=tr3_i16(a+18)-sample*rate;if(remaining<rate)rate=remaining;
    if(fraction && rate>0 && at+a[5]*2+6<=l->frames.count*2)top+=(tr3_i16(l->frames.data+at+a[5]*2+4)-top)*fraction/rate;
    return (int16_t)top;
}
/* CreatureCreature 415650 stops at self in the room's item list. */
static int creature_avoid(const HomeWorld *w,const Tr3HomeItem *p){
    const Tr3HomeItem *first=NULL;
    for(unsigned i=0;i<w->count;i++){
        const Tr3HomeItem *q=w->items+i;
        if(q->room!=p->room || q->room_order<=p->room_order || q->object==0 || q->status!=1 || q->health<=0)continue;
        int dx=abs(q->x-p->x),dz=abs(q->z-p->z);
        /* All living Home actors (targets and both Winstons) have radius 102. */
        if((dx>dz?dx+(dz>>1):dz+(dx>>1))>=(p->object==45?256:(p->object==42 || p->object==44)?204:p->object==46?128:p->object==287?512:((p->object==22 || p->object==41) || p->object==288 || (p->object==25 || p->object==32 || p->object==26) || p->object==28 || p->object==70)?341:(p->object==27 || p->object==29 || p->object==35)?204:102)+(q->object==45?256:(q->object==42 || q->object==44)?204:q->object==46?128:q->object==287?512:((q->object==22 || q->object==41) || q->object==288 || (q->object==25 || q->object==32 || q->object==26) || q->object==28 || q->object==70)?341:(q->object==27 || q->object==29 || q->object==35)?204:102))continue;
        if(!first || q->room_order>first->room_order)first=q;
    }
    return first?(int16_t)(tr3_angle(first->z-p->z,first->x-p->x)-p->yaw):0;
}
/* Ground branch of CreatureAnimation 415940. Both Home Winstons use
   non-flying navigation, radius 102, and tilt=0. */
static void creature_move(Tr3Home *h,HomeCreature *c,int turn){
    HomeWorld *w=h->level->home_world;Tr3HomeItem *p=w->items+c->index;Tr3Lot *lot=&c->lot;
    int ox=p->x,oy=p->y,oz=p->z,oldbox=p->box,room=p->room;
    int oldheight=(unsigned)oldbox<h->level->boxes.count?tr3_i16(h->level->boxes.data+8*oldbox+4):p->y;
    creature_sector(h,&room,p->x,p->y,p->z);p->room=room;
    world_animate(h->level,p);if(p->status==2){c->enabled=0;world_deactivate(w,p);return;}
    int top=creature_frame_top(h->level,p),sample_y=p->y+top;
    creature_sector(h,&room,ox,sample_y,oz);creature_sector(h,&room,p->x,sample_y,p->z);
    int box=creature_box(h->level,room,p->x,p->z),height=(unsigned)box<h->level->boxes.count?tr3_i16(h->level->boxes.data+8*box+4):oldheight;
    int next=(p->object==69 || p->object==34)?box:(unsigned)box<h->level->boxes.count?c->nodes[box].exit:2047;
    int nextheight=(unsigned)next<h->level->boxes.count?tr3_i16(h->level->boxes.data+8*next+4):height;
    if(box==2047 || tr3_nav_zone(h->level,lot,((HomeWorld *)h->level->home_world)->flipped,oldbox)!=tr3_nav_zone(h->level,lot,((HomeWorld *)h->level->home_world)->flipped,box) || oldheight-height>lot->step || oldheight-height<lot->drop){
        int tile=p->x>>10;
        if(tile<(ox>>10))p->x=ox&~1023;else if(tile>(ox>>10))p->x=ox|1023;
        /* Original 415ba3 also compares the X tile against old Z. */
        if(tile<(oz>>10))p->z=oz&~1023;else if(tile>(oz>>10))p->z=oz|1023;
        creature_sector(h,&room,p->x,sample_y,p->z);box=creature_box(h->level,room,p->x,p->z);
        if((unsigned)box>=h->level->boxes.count){p->x=ox;p->y=oy;p->z=oz;return;}
        height=tr3_i16(h->level->boxes.data+8*box+4);next=(p->object==69 || p->object==34)?box:c->nodes[box].exit;nextheight=(unsigned)next<h->level->boxes.count?tr3_i16(h->level->boxes.data+8*next+4):height;
    }
    int x=p->x,z=p->z,fx=x&1023,fz=z&1023,dx=0,dz=0,radius=p->object==45?256:(p->object==42 || p->object==44)?204:p->object==46?128:p->object==287?512:((p->object==22 || p->object==41) || p->object==288 || (p->object==25 || p->object==32 || p->object==26) || p->object==28 || p->object==70)?341:(p->object==27 || p->object==29 || p->object==35)?204:102,max=1024-radius,yaw=(int16_t)p->yaw;
#define BAD(xx,zz,nh) creature_bad_floor(h,lot,(xx),sample_y,(zz),height,(nh),room)
    if(fz<radius){
        if(BAD(x,z-radius,nextheight))dz=radius-fz;
        if(fx<radius){
            if(BAD(x-radius,z,nextheight))dx=radius-fx;
            else if(!dz && BAD(x-radius,z-radius,nextheight)){if(yaw> -24576 && yaw<8192)dz=radius-fz;else dx=radius-fx;}
        }else if(fx>max){
            if(BAD(x+radius,z,nextheight))dx=max-fx;
            else if(!dz && BAD(x+radius,z-radius,nextheight)){if(yaw> -8192 && yaw<24576)dz=radius-fz;else dx=max-fx;}
        }
    }else if(fz>max){
        if(BAD(x,z+radius,nextheight))dz=max-fz;
        if(fx<radius){
            if(BAD(x-radius,z,nextheight))dx=radius-fx;
            else if(!dz && BAD(x-radius,z+radius,nextheight)){if(yaw> -8192 && yaw<24576)dx=radius-fx;else dz=max-fz;}
        }else if(fx>max){
            if(BAD(x+radius,z,nextheight))dx=max-fx;
            else if(!dz && BAD(x+radius,z+radius,nextheight)){if(yaw> -24576 && yaw<8192)dx=max-fx;else dz=max-fz;}
        }
    }else if(fx<radius){if(BAD(x-radius,z,nextheight))dx=radius-fx;}
    else if(fx>max && BAD(x+radius,z,nextheight))dx=max-fx;
#undef BAD
    p->x+=dx;p->z+=dz;if(dx || dz){creature_sector(h,&room,p->x,sample_y,p->z);p->yaw=(int16_t)(p->yaw+turn);}
    int avoid=p->speed && p->health>0?creature_avoid(w,p):0;
    if(avoid){p->yaw=(int16_t)(p->yaw-(abs(avoid)<2048?avoid:avoid>0?2048:-2048));return;}
    Sector s=creature_sector(h,&room,p->x,sample_y,p->z);
    /* CreatureAnimation 4160f8..4162bf, airborne non-water creature branch. */
    if(lot->fly){
        int dy=c->target[1]-p->y;if(dy>lot->fly)dy=lot->fly;else if(dy< -lot->fly)dy=-lot->fly;
        if(p->y+dy>s.floor){if(p->y>s.floor){p->x=ox;p->z=oz;dy=-lot->fly;}else{dy=0;p->y=s.floor;}}
        else if((p->object==25 || p->object==32 || p->object==26)){if(p->y+dy+top<s.ceiling){if(p->y+top<s.ceiling){p->x=ox;p->z=oz;dy=lot->fly;}else dy=0;}}
        else {int water_room=room;creature_sector(h,&water_room,p->x,sample_y+256,p->z);if((unsigned)water_room<h->level->room_count && (h->level->rooms[water_room].flags&0x81))dy=-lot->fly;room=water_room;}
        p->y+=dy;s=creature_sector(h,&room,p->x,sample_y,p->z);p->floor=s.floor;
        int pitch=p->speed?(int16_t)tr3_angle(p->speed,-dy):0;if(pitch< -3640)pitch=-3640;else if(pitch>3640)pitch=3640;
        if(pitch<p->pitch-182)p->pitch-=182;else if(pitch>p->pitch+182)p->pitch+=182;else p->pitch=pitch;
        p->room=room;world_link_room(w,p);return;
    }
    if(p->y+top<s.ceiling){p->x=ox;p->y=oy;p->z=oz;}
    s=creature_sector(h,&room,p->x,p->y,p->z);p->floor=s.floor;
    if(p->y>s.floor)p->y=s.floor;else if(s.floor-p->y>64)p->y+=64;else if(p->y<s.floor)p->y=s.floor;
    p->pitch=0;s=creature_sector(h,&room,p->x,p->y-512,p->z);if((unsigned)room<h->level->room_count && (h->level->rooms[room].flags&1))p->health=0;p->room=room;world_link_room(w,p);
}
static void world_creature_control(Tr3Home *h,int i){
    HomeWorld *w=h->level->home_world;
    {
        HomeCreature *c=w->creatures+i;if(c->index<0)return;Tr3HomeItem *p=w->items+c->index;if(!p->active)return;
        if(!c->enabled)creature_enable(h,c);
        p->box=creature_box(h->level,p->room,p->x,p->z);int enemybox=creature_box(h->level,h->room,h->x,h->z);
        Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},enemy={h->x,h->y,h->z,h->yaw,enemybox,h->health,0};
        int zone=tr3_nav_zone(h->level,&c->lot,((HomeWorld *)h->level->home_world)->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,((HomeWorld *)h->level->home_world)->flipped,enemybox);
        if((unsigned)enemybox<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*enemybox+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
        tr3_winston_mood(h->level,&c->lot,c->nodes,w->flipped,&a,&enemy,&c->mood,zone,ez,&w->control_random,c->target);
        int turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
        int move=h->motion_valid?h->motion_angle:h->yaw;
        int dx=h->x-p->x+((14*h->speed*sine(move))>>14),dz=h->z-p->z+((14*h->speed*sine(move+16384))>>14);
        int angle=(int16_t)(tr3_angle(dz,dx)-a.yaw),distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
        if(i==1 && !p->item_flags[1]){HomeCreature *other=w->creatures;if(other->index>=0 && other->enabled){w->items[other->index].status=3;world_deactivate(w,w->items+other->index);other->enabled=0;}}
        const uint8_t *model=tr3_model(h->level,(unsigned)p->object);
        Tr3Winston d={.state=p->state,.goal=p->goal,.required=p->required,.health=p->health,.animation=p->animation,.frame=p->frame,.timer=p->item_flags[0],.max_turn=c->max_turn,.flags=c->flags,.touching=p->touch,.hit=p->hit,.targeted=w->pistols.target==c->index,.distance=distance,.ahead=angle> -16384 && angle<16384,.random=i?w->control_random:w->draw_random};
        tr3_winston_decide(h->level,&d,i,model?tr3_u16(model+16):0);
        if(i)w->control_random=d.random;else w->draw_random=d.random;
        p->goal=d.goal;p->state=d.state;p->required=d.required;p->health=d.health;p->animation=d.animation;p->frame=d.frame;p->item_flags[0]=d.timer;c->max_turn=d.max_turn;c->flags=d.flags;
        p->sound_count=d.sound_count;memcpy(p->sounds,d.sounds,sizeof p->sounds);
        for(int j=0;j<p->sound_count;j++)world_sound(h,p->sounds[j],p->room,p->x,p->y,p->z,0);
        creature_move(h,c,turn);
    }
}
#endif


static inline void world_creatures(Tr3Home *h){for(int i=0;i<2;i++)world_creature_control(h,i);}
