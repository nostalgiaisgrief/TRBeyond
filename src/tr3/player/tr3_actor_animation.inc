static void home_sound_emit(Tr3Home *h,int id,unsigned flags){
    Tr3HomeSound event={id,h->room,h->x,h->y,h->z,flags};
    if(h->sound_sink)h->sound_sink(h->sound_user,&event,tr3_home_sound_random(h));
    if(h->sound_count<16){h->sound_flags[h->sound_count]=flags;h->sounds[h->sound_count++]=id;}
}

static int sine(int angle){
    unsigned a=(unsigned)angle&65535;
    unsigned phase=a&32767;
    if(phase>16384)phase=32768-phase;
    int value=(int)lround(sin((phase&~15u)*0.00009587379924285257)*16384);
    return a>=32768?-value:value;
}
static const uint8_t *anim(const Tr3Home *h){
    return h->level->animations.data+32*h->animation;
}
static void set_anim(Tr3Home *h,int id,int frame){
    if((unsigned)id>=h->level->animations.count)return;
    h->animation=id;
    const uint8_t *a=anim(h);
    h->frame=frame<0?tr3_u16(a+16):frame;
    h->state=tr3_u16(a+6);
}
static void end_commands(Tr3Home *h,const uint8_t *a){
    unsigned at=tr3_u16(a+30);
    static const int args[]={0,3,2,0,0,2,2};
    for(unsigned n=0;n<tr3_u16(a+28) && at<h->level->commands.count;n++){
        const uint8_t *p=h->level->commands.data+2*at;
        unsigned op=tr3_u16(p);
        if(op>=sizeof args/sizeof *args || at+1+args[op]>h->level->commands.count)return;
        if(op==2){h->fall=h->jump_velocity?h->jump_velocity:tr3_i16(p+2);h->jump_velocity=0;h->speed=tr3_i16(p+4);h->gravity=1;}
        if(op==3)h->hands_busy=0;
        if(op==1){
            int x=tr3_i16(p+2),z=tr3_i16(p+6);
            h->x+=(x*sine(h->yaw+16384)+z*sine(h->yaw))>>14;
            h->z+=(z*sine(h->yaw+16384)-x*sine(h->yaw))>>14;
            h->y+=tr3_i16(p+4);
        }
        at+=1+args[op];
    }
}
static int water_height(const Tr3Home *h);
static void animation_sounds(Tr3Home *h){
    const uint8_t *a=anim(h);unsigned at=tr3_u16(a+30);
    static const int words[]={0,3,2,0,0,2,2};
    for(unsigned n=0;n<tr3_u16(a+28) && at<h->level->commands.count;n++){
        unsigned op=tr3_u16(h->level->commands.data+2*at++);
        if(op>=7 || at+words[op]>h->level->commands.count)return;
        const uint8_t *p=h->level->commands.data+2*at;at+=words[op];
        if(op==6 && tr3_u16(p)==h->frame && (tr3_u16(p+2)&0x3fff)==32 && h->frame_sink)
            h->frame_sink(h->sound_user,h,TR3_FRAME_FOOTPRINT,tr3_u16(p+2)&0xc000,tr3_home_draw_random(h));
        if(op==6 && tr3_u16(p)==h->frame && (tr3_u16(p+2)&0x3fff)==12)h->hands_busy=0;
        if(op==6 && tr3_u16(p)==h->frame && (tr3_u16(p+2)&0x3fff)==0){
            /* Turn180 effect, original 42ece0. */
            h->yaw=(int16_t)(h->yaw+32768);h->pitch=-h->pitch;
        }
        if(op==6 && tr3_u16(p)==h->frame && (tr3_u16(p+2)&0x3fff)==3 && h->bubble_events<4){
            int m[12],*point=h->bubble_points[h->bubble_events++];tr3_home_visual_joint(h,14,0,m);
            for(int i=0;i<3;i++)point[i]=(int)(((int64_t)m[i*4+1]*-4+(int64_t)m[i*4+2]*64+m[i*4+3])>>14);
            point[3]=h->room;home_sound_emit(h,37,1);
            uint32_t *seed=tr3_home_sound_random(h);*seed=*seed*0x41c64e6du+12345u;
            int count=((*seed>>10)&3)+2;
            if(h->bubble_sink)h->bubble_sink(h->sound_user,point,count,seed);
        }
        if(op==5 && tr3_u16(p)==h->frame){
            unsigned sound=tr3_u16(p+2),condition=sound&0xc000;
            int surface=water_height(h),submerged=surface!=-32512 && surface<h->y;
            if(condition==0x4000 && submerged)continue;
            if(condition==0x8000 && (!submerged || (h->level->rooms[h->room].flags&128)))continue;
            home_sound_emit(h,sound&0x3fff,2);
        }
    }
}
static void advance(Tr3Home *h){
    const uint8_t *a=anim(h);
    h->frame++;
    unsigned first=tr3_u16(a+26),count=tr3_u16(a+24);
    if(h->state!=h->goal && first+count<=h->level->changes.count){
        for(unsigned i=0;i<count;i++){
            const uint8_t *change=h->level->changes.data+(first+i)*6;
            if(tr3_u16(change)!=h->goal)continue;
            unsigned n=tr3_u16(change+2),base=tr3_u16(change+4);
            for(unsigned j=0;j<n && base+j<h->level->ranges.count;j++){
                const uint8_t *r=h->level->ranges.data+(base+j)*8;
                if(h->frame>=tr3_i16(r) && h->frame<=tr3_i16(r+2)){
                    set_anim(h,tr3_u16(r+4),tr3_u16(r+6));animation_sounds(h);return;
                }
            }
        }
    }
    if(h->frame>tr3_u16(a+18)){
        end_commands(h,a);set_anim(h,tr3_u16(a+20),tr3_u16(a+22));
    }
    animation_sounds(h);
}
