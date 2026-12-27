/* Traversal drivers from the PC executable. Heights increase downwards. */
static int bounded(int n,int lo,int hi){return n<lo?lo:n>hi?hi:n;}
static int damp_angle(int n){return n-bounded(n,-364,364);}
static int wet(const Tr3Home *h,int room){
    return (unsigned)room<h->level->room_count && (h->level->rooms[room].flags&1);
}
static int water_height(const Tr3Home *h){
    Sector s=sector(h->level,h->room,h->x,h->z);
    for(unsigned i=0;i<h->level->room_count && s.room>=0;i++){
        int submerged=wet(h,s.room);
        unsigned link=submerged?s.sky:s.pit;
        if(link==255)return submerged?s.ceiling:-32512;
        Sector next=sector(h->level,link,h->x,h->z);
        if(wet(h,next.room)!=submerged)return submerged?s.ceiling:s.floor;
        s=next;
    }
    return -32512;
}
/* Original underwater contact response, tomb3.exe 44ee60..44efbb. */
static int underwater_contact(Tr3Home *h,int x,int y,int z){
    HomeContact c={0};c.radius=300;c.positive=32512;c.ceiling=400;c.flags=16;
    c.old[0]=x;c.old[1]=y;c.old[2]=z;
    c.facing=(int16_t)(h->yaw+(h->pitch < -16384 || h->pitch > 16384?32768:0));
    int body=abs((762*sine(h->pitch))>>14);if(body<200)body=200;c.negative=-body;
    home_contact(h,&c,h->x,h->y+body/2,h->z,h->room,body);
    h->x+=c.shift[0];h->y+=c.shift[1];h->z+=c.shift[2];
    switch(c.type){
    case 1:if(h->pitch>8190)h->pitch+=364;else if(h->pitch< -8190)h->pitch-=364;else h->fall=0;break;
    case 8:if(h->pitch>=-8190)h->pitch-=364;break;
    case 16:h->fall=0;break;
    case 2:h->yaw=(int16_t)(h->yaw+910);break;
    case 4:h->yaw=(int16_t)(h->yaw-910);break;
    case 32:h->x=x;h->y=y;h->z=z;h->fall=0;return 0;
    }
    if(c.mid.floor<0){h->y+=c.mid.floor;h->pitch+=364;}
    return 1;
}
#include "../world/tr3_current.h"
static void water_current(Tr3Home *h,int radius,int ceiling,int negative){
 HomeWorld *w=h->level->home_world;if(!w || !w->enabled || (!w->current_sink && !w->current_velocity[0] && !w->current_velocity[1]))return;
 int index=w->current_sink-1;w->current_sink=0;
 int sink[4],*active=NULL,pos[]={h->x,h->y,h->z};
 if((unsigned)index<h->level->cameras.count){const uint8_t *raw=h->level->cameras.data+16*index;for(int i=0;i<3;i++)sink[i]=tr3_i32(raw+4*i);sink[3]=tr3_i16(raw+12);active=sink;}
 HomeContact c={0};c.radius=radius;c.positive=32512;c.negative=negative;c.ceiling=ceiling;c.flags=16;
 c.old[0]=h->x;c.old[1]=h->y;c.old[2]=h->z;
 tr3_current_move(pos,w->current_velocity,active);h->x=pos[0];h->y=pos[1];h->z=pos[2];
 if(!active && !w->current_velocity[0] && !w->current_velocity[1])return;
 c.facing=(int16_t)tr3_angle(h->z-c.old[2],h->x-c.old[0]);home_contact(h,&c,h->x,h->y+200,h->z,h->room,400);
 switch(c.type){
 case 1:if(h->pitch>6370)h->pitch=(int16_t)(h->pitch+364);else if(h->pitch< -6370)h->pitch=(int16_t)(h->pitch-364);else h->fall=0;break;
 case 8:h->pitch=(int16_t)(h->pitch-364);break;
 case 16:h->fall=0;break;
 case 2:h->yaw=(int16_t)(h->yaw+910);break;
 case 4:h->yaw=(int16_t)(h->yaw-910);break;
 }
 if(c.mid.floor<0)h->y+=c.mid.floor;
 h->x+=c.shift[0];h->y+=c.shift[1];h->z+=c.shift[2];
}
static void swim_underwater(Tr3Home *h,unsigned keys){
    int dir=!!(keys&TR3_RIGHT)-!!(keys&TR3_LEFT);
    if(h->state==44){
        h->fall=h->fall>8?h->fall-8:0;h->pitch=damp_angle(h->pitch);
    }else if(h->health<=0 && (h->state==13 || h->state==17 || h->state==18))h->goal=44;
    else if(h->state==35){
        if(keys&TR3_FORWARD)h->pitch-=182;
    }else if(h->state==66)h->fall=0;
    else if(h->state==67 || h->state==39 || h->state==40){/* Interaction controls have no swimming input. */}
    else if(keys&TR3_ROLL)set_anim(h,203,-1);
    else{
        if(keys&TR3_FORWARD)h->pitch-=364;
        else if(keys&TR3_BACK)h->pitch+=364;
        h->turn=bounded(h->turn+dir*409,-1092,1092);h->roll+=dir*546;
        if(h->state==17){
            h->fall=bounded(h->fall+8,0,200);
            if(!(keys&TR3_JUMP))h->goal=18;
        }else{
            if(keys&TR3_JUMP)h->goal=17;
            h->fall=h->fall>6?h->fall-6:0;
            if(h->state==18 && h->fall<=133)h->goal=13;
        }
    }
    h->turn=damp_angle(h->turn);h->yaw=(int16_t)(h->yaw+h->turn);
    h->pitch=bounded(h->pitch,-15470,15470);h->roll=bounded(damp_angle(h->roll),-4004,4004);
    water_current(h,300,400,-400);
    advance(h);h->speed=animation_speed(h);
    int x=h->x,z=h->z,y=h->y;
    h->y-=(sine(h->pitch)*h->fall)>>16;
    int horizontal=sine(h->pitch+16384);
    h->x+=(((sine(h->yaw)*h->fall)>>16)*horizontal)>>14;
    h->z+=(((sine(h->yaw+16384)*h->fall)>>16)*horizontal)>>14;
    if(h->state==44){
        h->health=h->air=-1;h->hands_busy=1;
        int water=water_height(h);if(water!=-32512 && water<h->y-100)h->y-=5;
    }
    if(!underwater_contact(h,x,y,z))return;
    Sector s=actor_sector(h,h->x,h->y,h->z);
    if(s.room>=0)h->room=s.room;
    int surface=water_height(h);
    if(surface!=-32512 && s.floor>=surface && s.floor-surface<=512){
        set_anim(h,192,-1);h->state=55;h->goal=2;h->water=4;
        h->y=s.floor;h->pitch=h->roll=h->gravity=h->fall=h->speed=0;
    }
}
static void surface_swim(Tr3Home *h,unsigned keys){
    int dir=!!(keys&TR3_RIGHT)-!!(keys&TR3_LEFT);
    int turn=h->state==33 || h->state==34?728:364;
    h->yaw=(int16_t)(h->yaw+dir*turn);
    if(h->state==33){
        h->fall=bounded(h->fall-4,0,60);
        if(keys&TR3_FORWARD)h->goal=34;
        else if(keys&TR3_BACK)h->goal=47;
        if(keys&TR3_STEP_LEFT)h->goal=48;
        else if(keys&TR3_STEP_RIGHT)h->goal=49;
        if(!(keys&TR3_JUMP))h->dive_count=0;
        else if(++h->dive_count==10)h->goal=17;
    }else{
        unsigned held=h->state==34?TR3_FORWARD:h->state==47?TR3_BACK:h->state==48?TR3_STEP_LEFT:TR3_STEP_RIGHT;
        if(!(keys&held) || (h->state==34 && (keys&TR3_JUMP)))h->goal=33;
        h->dive_count=0;h->fall=bounded(h->fall+8,0,60);
    }
    h->roll=damp_angle(h->roll);water_current(h,100,100,-128);advance(h);
    int x=h->x,z=h->z;
    h->x+=(sine(h->swim_angle)*h->fall)>>16;h->z+=(sine(h->swim_angle+16384)*h->fall)>>16;
    h->swim_angle=h->yaw+(h->state==47?32768:h->state==48?-16384:h->state==49?16384:0);
    /* SurfaceCollision 44e670 uses all six probes, including corner and
       side contacts; a single forward floor query misses diagonal pool walls. */
    HomeContact c={0};c.radius=100;c.positive=32512;c.negative=h->state==34?-384:-128;c.ceiling=100;
    c.facing=(int16_t)h->swim_angle;c.old[0]=x;c.old[1]=h->y;c.old[2]=z;
    if(h->state==33 && h->goal==17){set_anim(h,119,-1);h->water=1;h->pitch=-8190;h->fall=80;}
    home_contact(h,&c,h->x,h->y+700,h->z,h->room,800);
    h->x+=c.shift[0];h->y+=c.shift[1];h->z+=c.shift[2];
    if((c.type&57) || (c.mid.floor<0 && (c.mid.type==2 || c.mid.type==3))){
        h->fall=0;h->x=c.old[0];h->y=c.old[1];h->z=c.old[2];
    }else if(c.type==2)h->yaw=(int16_t)(h->yaw+910);
    else if(c.type==4)h->yaw=(int16_t)(h->yaw-910);
    int surface=water_height(h);
    if(surface-h->y<=-100){set_anim(h,119,-1);h->state=35;h->goal=17;h->water=1;h->pitch=-8190;h->fall=80;}
    else if(c.type!=1 && c.mid.type!=2 && c.mid.type!=3 && c.mid.floor<0){
        if(c.mid.floor< -128){set_anim(h,190,-1);h->state=55;h->goal=2;}
        else if(h->goal==48 || h->goal==49)h->goal=h->goal==48?22:21;
        else{set_anim(h,177,-1);h->goal=65;}
        h->y+=c.front.floor+695;h->water=4;h->gravity=h->fall=h->speed=h->pitch=h->roll=0;
    }
    /* LaraTestWaterClimbOut 44e450: both hands, front and middle ceilings
       and the actual contact normal constrain a climb from the surface. */
    int step=c.front.floor+700;
    if(h->state==34 && c.type==1 && (keys&TR3_ACTION) && !h->hands_busy &&
       abs(c.left2.floor-c.right2.floor)<60 && c.front.ceiling<=0 && c.mid.ceiling<=-384 && step> -512 && step<=316){
        int face=(int16_t)((h->yaw+8192)&0xc000);
        if(abs((int16_t)(face-h->yaw))<=6370){
            h->y+=step-5;
            Sector above=actor_sector(h,h->x,h->y-381,h->z);if(above.room>=0)h->room=above.room;
            if(face==0)h->z=(h->z&~1023)+1124;
            else if(face==-32768)h->z=(h->z&~1023)-100;
            else if(face==16384)h->x=(h->x&~1023)+1124;
            else h->x=(h->x&~1023)-100;
            set_anim(h,step< -128?111:step<128?191:193,-1);
            h->state=55;h->goal=2;h->water=h->speed=h->fall=h->pitch=h->roll=h->gravity=0;
            h->yaw=face;h->hands_busy=1;
        }
    }
    Sector s=actor_sector(h,h->x,h->y+(h->water==2?100:h->water==1?0:-381),h->z);
    if(s.room>=0)h->room=s.room;
}
static int water_step(Tr3Home *h,unsigned keys){
    int old_water=h->water;
    int surface=water_height(h),height=h->y-surface;
    Sector here=actor_sector(h,h->x,h->y,h->z);
    /* LaraControl 44c80f: wading precedes the water-state transition. */
    if(h->water_sink)h->water_sink(h->sound_user,h,0,tr3_home_sound_random(h));
    if(h->water==0 && surface!=-32512 && height>=256){
        if(here.floor-surface>474 && wet(h,h->room)){
            h->water=1;h->y+=100;h->gravity=0;h->pitch=h->state==53?-15470:-8190;
            if(h->state==52 || h->state==53){h->goal=35;advance(h);h->fall*=2;}
            else{set_anim(h,112,-1);h->goal=17;h->fall=h->fall*3/2;}
            if(h->water_sink)h->water_sink(h->sound_user,h,1,tr3_home_sound_random(h));
        }else if(here.floor-surface<=474 && height>256){
            h->water=4;
            if(!h->gravity)h->goal=2;
            else{set_anim(h,177,-1);h->goal=65;h->gravity=h->fall=0;}
        }
    }else if(h->water==4){
        if(surface==-32512 || height<256){h->water=0;if(h->state==65)h->goal=1;}
        else if(height>730){
            set_anim(h,h->state==16?140:h->state==21?144:h->state==22?143:116,-1);
            h->goal=h->state;h->water=2;h->y=surface+1;h->fall=h->pitch=h->roll=0;
        }
    }else if(h->water==1 && !wet(h,h->room) && surface!=-32512 && abs(height)<256){
        /* LaraControl 44cca0, in addition to animation 114's own commands. */
        set_anim(h,114,-1);h->goal=33;h->water=2;h->y=surface+1;
        home_sound_emit(h,36,2);
        h->fall=h->pitch=h->roll=0;h->dive_count=11;
    }
    if((h->water==1 || h->water==2) && !wet(h,h->room) &&
       (surface==-32512 || (h->water==1 && abs(height)>=256))){
        h->water=0;set_anim(h,34,-1);h->goal=3;h->gravity=1;
        h->speed=h->fall/4;h->fall=h->pitch=h->roll=0;
    }
    /* 44ce83 / 44cec8: breathing counters updated after water transitions. */
    if(h->health>=0){
        if(h->water==1){if(--h->air<0){h->air=-1;h->health-=5;}}
        else if(h->water==2){h->air+=10;if(h->air>1800)h->air=1800;}
        else h->air=1800;
    }
    camera_control(h);
    if(old_water==4 && h->water==0 && h->camera_control[1]==-1820)h->camera_control[1]=-4004;
    if(h->water==1){swim_underwater(h,keys);return 1;}
    if(h->water==2){surface_swim(h,keys);return 1;}
    return 0;
}
static int ladder_face(const Tr3Home *h,int x,int y,int z){
    int quadrant=(((unsigned)h->yaw+8192)>>14)&3;
    Sector s=actor_sector(h,x,y,z);
    return (s.climb & (1<<quadrant))!=0;
}
static int ladder_mount(Tr3Home *h,int x,int z){
    int facing=(int16_t)((h->yaw+8192)&0xc000);
    if(!h->can_climb || abs((int16_t)(h->yaw-facing))>5460 || !ladder_face(h,x,h->y-381,z))return 0;
    int sx=sine(facing)/16384,sz=sine(facing+16384)/16384;
    int fx=x+100*sx,fz=z+100*sz;
    Sector front=actor_sector(h,fx,h->y-381,fz);
    if(front.floor>h->y-384 || ((x>>10)==(fx>>10) && (z>>10)==(fz>>10)))return 0;
    if(sx)h->x=sx>0?(fx&~1023)-101:(fx|1023)+102;
    if(sz)h->z=sz>0?(fz&~1023)-101:(fz|1023)+102;
    h->yaw=facing;set_anim(h,11,-1);
    if(h->water!=4 && h->y-front.floor>=1920){
        h->jump_velocity=-116;h->goal=28;
    }else h->goal=56;
    advance(h);h->speed=h->gravity=h->fall=0;
    return 1;
}
/* 448e60 tests the ceiling at each hand and the shelf four units beyond it. */
static int ladder_up_hand(const Tr3Home *h,int y,int side,int *ledge,int *shift){
    int a=(h->yaw+8192)&0xc000,sx=sine(a)/16384,sz=sine(a+16384)/16384;
    int x=h->x+100*sx+side*sz,z=h->z+100*sz-side*sx;
    int hands=y-768;
    Sector near=actor_sector(h,x,hands,z);
    *shift=near.ceiling+256-hands;
    if(*shift>70)return 0;
    if(*shift<0)*shift=0;
    Tr3Home query=*h;query.room=near.room;
    Sector far=actor_sector(&query,x+4*sx,hands,z+4*sz);
    *ledge=far.floor-hands;
    if(far.floor==-32512)return 1;
    if(*ledge>128){
        if(far.ceiling-hands>=512)return 1;
        return far.floor-far.ceiling>762?-1:0;
    }
    if(*ledge>*shift)*shift=*ledge;
    near=actor_sector(h,x,hands+512,z);query.room=near.room;
    Sector below=actor_sector(&query,x+4*sx,hands+512,z+4*sz);
    return below.ceiling-hands<=*ledge || below.ceiling-hands>=512;
}
static int ladder_up(const Tr3Home *h,int y,int *adjust){
    int l=0,r=0,ls=0,rs=0;
    int a=ladder_up_hand(h,y,-220,&l,&ls),b=ladder_up_hand(h,y,220,&r,&rs);
    if(!a || !b)return 0;
    if(a<0 || b<0){*adjust=(l+r)/2-256;return abs(l-r)<=120?-1:-2;}
    if(ls && rs && ((ls<0)!=(rs<0)))return 0;
    *adjust=!ls?rs:!rs?ls:ls<0?(ls<rs?ls:rs):(ls>rs?ls:rs);return 1;
}
/* Original LaraTestClimbPos / LaraTestClimb (449090 / 448be0).
   -1 means hands can hold but the feet cannot remain on the ladder. */
static int ladder_test_radius(const Tr3Home *h,int radius,int side,int origin,int height,int *shift){
    *shift=0;if(!h->can_climb)return 0;
    int a=(h->yaw+8192)&0xc000,sx=sine(a)/16384,sz=sine(a+16384)/16384;
    int x=h->x+radius*sx+side*sz,z=h->z+radius*sz-side*sx,y=h->y+origin;
    Sector near=actor_sector(h,x,y-128,z);
    if(near.floor==-32512)return 0;
    int floor=near.floor-y-height-128;if(floor< -70)return 0;if(floor<0)*shift=floor;
    int ceiling=near.ceiling-y;if(ceiling>70)return 0;
    if(ceiling>0){if(*shift)return 0;*shift=ceiling;}
    int hang=floor+height>=900;
    Tr3Home q=*h;q.room=near.room;
    Sector far=actor_sector(&q,x+4*sx,y,z+4*sz);
    floor=far.floor==-32512?-32512:far.floor-y;
    if(floor>70){
        ceiling=far.ceiling-y;
        if(ceiling>=512)return 1;
        if(ceiling>442){if(*shift>0)return hang?-1:0;*shift=ceiling-512;return 1;}
        if(ceiling>0)return hang?-1:0;
        if(ceiling<=-70 || !hang || *shift>0)return 0;
        if(*shift>ceiling)*shift=ceiling;return -1;
    }
    if(floor>0){if(*shift<0)return 0;if(floor>*shift)*shift=floor;}
    near=actor_sector(h,x,y+height,z);q.room=near.room;
    far=actor_sector(&q,x+4*sx,y+height,z+4*sz);
    if(far.ceiling==-32512)return 1;
    ceiling=far.ceiling-y;
    if(ceiling<=floor || ceiling>=512)return 1;
    if(ceiling>442 && *shift<=0){*shift=ceiling-512;return 1;}
    return hang?-1:0;
}
static int ladder_test(const Tr3Home *h,int side,int origin,int height,int *shift){
    return ladder_test_radius(h,100,side,origin,height,shift);
}
static int ladder_stance_radius(Tr3Home *h,int radius){
    int a,b;
    if(ladder_test_radius(h,radius,radius+120,-700,512,&a)!=1 ||
       ladder_test_radius(h,radius,-radius-120,-700,512,&b)!=1)return 0;
    if(a && b && ((a<0)!=(b<0)))return 0;
    h->y+=!a?b:!b?a:a<0?(a<b?a:b):(a>b?a:b);return 1;
}
static int ladder_stance(Tr3Home *h){return ladder_stance_radius(h,100);}
static void ladder_step(Tr3Home *h,unsigned keys){
    int left=keys&(TR3_LEFT|TR3_STEP_LEFT),right=keys&(TR3_RIGHT|TR3_STEP_RIGHT);
    int old_anim=h->animation,old_frame=h->frame;
    if(h->state==56){
        if(left)h->goal=58;
        else if(right)h->goal=60;
        else if(keys&TR3_JUMP){h->goal=25;h->hands_busy=0;h->ladder_side=32768;}
    }else if((h->state==58 && !left) || (h->state==60 && !right))h->goal=56;
    advance(h);h->speed=h->state==58 || h->state==60?animation_speed(h):0;
    if(h->state==25)return;
    if(!(keys&TR3_ACTION)){
        int angle=h->yaw+h->ladder_side;
        h->x+=(h->speed*sine(angle))>>14;h->z+=(h->speed*sine(angle+16384))>>14;
        h->motion_angle=(int16_t)angle;h->motion_valid=1;
        set_anim(h,34,-1);h->goal=3;h->gravity=1;h->speed=2;h->fall=1;h->hands_busy=0;return;
    }
    Sector here=actor_sector(h,h->x,h->y-381,h->z);
    int adjust=0;
    if(h->animation==164){
        if((keys&TR3_FORWARD) && h->goal!=19){
            int result=ladder_up(h,h->y,&adjust);
            h->goal=result>0?57:result==-1?19:56;if(result && result!=-2)h->y+=adjust;
        }else if((keys&TR3_BACK) && h->goal!=10){
            Tr3Home below=*h;below.y+=256;int a=0,b=0;
            int left=ladder_test(&below,220,-512,512,&a),right=ladder_test(&below,-220,-512,512,&b);
            h->goal=56;
            if(left && right && !(a && b && ((a<0)!=(b<0)))){
                if(left!=1 || right!=1)h->goal=10;
                else{h->goal=61;h->y+=!a?b:!b?a:a<0?(a<b?a:b):(a>b?a:b);}
            }
        }
    }
    if(h->animation==161 || h->animation==168){
        int up=h->animation==161,frame=h->frame-tr3_u16(anim(h)+16);
        if(frame==0 || frame==28 || frame==29 || frame==57){
            int offset=(frame==0?0:frame==57?512:256)*(up?-1:1);
            int ascent=up?ladder_up(h,h->y+offset-256,&adjust):1;
            if(!(keys&(up?TR3_FORWARD:TR3_BACK)) || (up?!ascent:h->y+offset+256>=here.floor)){
                h->y+=offset;h->goal=56;if(offset)advance(h);
            }else if(up && ascent<0){
                h->y+=offset;h->goal=56;advance(h);if(ascent==-1){h->y+=adjust;h->goal=19;}
            }else h->goal=up?57:61;
        }
    }
    if(h->state==58 || h->state==60){
        int a=h->yaw+h->ladder_side,speed=animation_speed(h);
        h->ladder_side=h->state==58?-16384:16384;
        int x=h->x+((speed*sine(a))>>14),z=h->z+((speed*sine(a+16384))>>14);
        int side=h->state==58?-220:220;
        int oldx=h->x,oldz=h->z;h->x=x;h->z=z;
        int result=ladder_test(h,side,-512,512,&adjust);
        if(result==1){
            h->y+=adjust;h->goal=keys&TR3_LEFT?58:keys&TR3_RIGHT?60:56;
        }else if(result<0){
            h->goal=10;
            for(int i=0;i<256 && h->state!=10;i++)advance(h);
            h->speed=animation_speed(h);
            h->x=oldx;h->z=oldz;h->ledge=h->y+frame_bound(h,4);
        }else{
            h->x=oldx;h->z=oldz;
            h->goal=56;
            if(old_anim==164){set_anim(h,old_anim,old_frame);advance(h);h->speed=animation_speed(h);}
            else set_anim(h,164,-1);
        }
    }
    here=actor_sector(h,h->x,h->y-381,h->z);if(here.room>=0)h->room=here.room;
}
/* Monkey contact tests 440140, 43fee0 and 43ffd0 use the 600-unit body. */
static int monkey_clear(Tr3Home *h,int side,int idle){
    HomeContact c={0};c.radius=100;c.positive=32512;c.negative=side>0?-384:-32512;
    c.facing=(int16_t)(h->yaw+side);c.old[0]=h->x;c.old[1]=h->y;c.old[2]=h->z;
    home_contact(h,&c,h->x,h->y,h->z,h->room,600);
    int d=abs(c.mid.ceiling-c.front.ceiling);
    if(d>50 || (idle && !side && d==50))return 0;
    if(!side)return c.type!=1;
    int lateral=abs((int16_t)h->yaw)>=8192 && abs((int16_t)h->yaw)<=24576;
    if(side<0)return !((!lateral && c.type==1) || c.type==2 || (lateral && c.type==4));
    return !((!lateral && c.type==1) || (lateral && (c.type==1 || c.type==4 || c.type==2)));
}
static int climb_step(Tr3Home *h,unsigned keys){
    if(h->state>=56 && h->state<=61){ladder_step(h,keys);return 1;}
    if(!((h->state>=75 && h->state<=79) || h->state==82 || h->state==83))return 0;
    int dir=!!(keys&TR3_RIGHT)-!!(keys&TR3_LEFT);
    int move_angle=h->yaw+h->monkey_side;
    if(h->state==75 && !(keys&TR3_ACTION)){
        h->camera_control[1]=-1820;
        set_anim(h,28,-1);h->goal=28;h->frame+=9;h->y+=256;
        h->drop_angle=h->monkey_side;h->monkey_side=0;h->gravity=1;h->speed=2;h->fall=1;
        return 0;
    }
    /* Original 4404e0 returns the monkey turnaround to idle after its animation. */
    if(h->state==79)h->goal=75;
    if(h->state==76){
        h->goal=keys&TR3_FORWARD?76:75;
        h->turn=bounded(h->turn+dir*409,-546,546);
    }else if(h->state==82 || h->state==83){
        int sign=h->state==82?-1:1;
        h->yaw=(int16_t)(h->yaw+273*sign);
        if(sign!=dir)h->goal=75;
    }else if(h->state==77 || h->state==78){
        if(!(keys&(h->state==77?TR3_STEP_LEFT:TR3_STEP_RIGHT)))h->goal=75;
    }
    h->turn=damp_angle(h->turn);h->yaw=(int16_t)(h->yaw+h->turn);
    advance(h);
    Sector here=actor_sector(h,h->x,h->y,h->z);
    h->monkey_side=h->state==77?-16384:h->state==78?16384:0;
    if(h->state==76 && h->camera_control[1]==-10920)h->camera_control[1]=1820;
    if(!here.monkey || !(keys&TR3_ACTION)){
        if(h->state==76)h->camera_control[1]=-1820;
        int speed=animation_speed(h);
        h->x+=(speed*sine(move_angle))>>14;h->z+=(speed*sine(move_angle+16384))>>14;
        set_anim(h,28,-1);h->goal=28;h->frame+=9;h->y+=256;
        h->drop_angle=h->monkey_side;h->monkey_side=0;h->gravity=1;h->speed=2;h->fall=1;return 1;
    }
    int a=move_angle;
    int speed=h->speed=animation_speed(h);
    int x=h->x+((speed*sine(a))>>14),z=h->z+((speed*sine(a+16384))>>14);
    h->x=x;h->z=z;
    Sector next=actor_sector(h,x,h->y,z);
    if(h->state==75){
        if((keys&TR3_FORWARD) && monkey_clear(h,0,1))h->goal=76;
        else if((keys&TR3_STEP_LEFT) && monkey_clear(h,-16384,1))h->goal=77;
        else if((keys&TR3_STEP_RIGHT) && monkey_clear(h,16384,1))h->goal=78;
        else if(dir)h->goal=dir<0?82:83;
        if(keys&TR3_STEP_LEFT)h->monkey_side=-16384;
        else if(keys&TR3_STEP_RIGHT)h->monkey_side=16384;
        h->y=next.ceiling+704;
    }else if((h->state==76 || h->state==77 || h->state==78) && !monkey_clear(h,h->monkey_side,0)){
        if(h->state==76)h->camera_control[1]=-1820;
        set_anim(h,234,-1);h->goal=75;
    }else h->y=next.ceiling+704;
    h->room=next.room;
    return 1;
}
