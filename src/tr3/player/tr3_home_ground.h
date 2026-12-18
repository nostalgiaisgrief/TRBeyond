/* State-specific grounded responses: 441f90, 442140, 440960, 4423b0,
   442490, 442a10, 442b50. All use the shared original contact solver. */
static void ground_shift(Tr3Home *h,HomeContact *c){
    h->x+=c->shift[0];h->y+=c->shift[1];h->z+=c->shift[2];
    c->shift[0]=c->shift[1]=c->shift[2]=0;
}
static void ground_stop(Tr3Home *h,const HomeContact *c,unsigned keys){
    if(c->old_state==2 || c->old_state==6 || c->old_state==7 || c->old_state==20){
        set_anim(h,c->old_animation,c->old_frame);h->state=c->old_state;
        h->goal=keys&TR3_LEFT?7:keys&TR3_RIGHT?6:2;advance(h);
        h->speed=animation_speed(h);
        h->x+=(h->speed*sine(h->motion_angle))>>14;h->z+=(h->speed*sine(h->motion_angle+16384))>>14;
    }else{int state=h->state;set_anim(h,11,-1);h->state=state;}
}
static int ground_slide(Tr3Home *h,HomeContact *c){
    int tx=c->tilt_x,tz=c->tilt_z;
    if(abs(tx)<=2 && abs(tz)<=2)return 0;
    int angle=tx>2?-16384:tx< -2?16384:0;
    if(tz>2 && tz>abs(tx))angle=-32768;
    if(tz< -2 && -tz>abs(tx))angle=0;
    int back=abs((int16_t)(angle-h->yaw))>16384,facing=(int16_t)(angle+(back?32768:0));
    ground_shift(h,c);
    if(h->state!=(back?32:24) || h->slide_angle!=angle){set_anim(h,back?104:70,-1);h->goal=h->state;h->yaw=facing;h->slide_angle=angle;h->motion_angle=angle;}
    return 1;
}
static int ground_deflect(Tr3Home *h,HomeContact *c){
    if(c->type==1 || c->type==16){ground_shift(h,c);h->gravity=0;h->speed=0;h->state=h->goal=2;return 1;}
    if(c->type==2 || c->type==4){ground_shift(h,c);h->yaw=(int16_t)(h->yaw+(c->type==2?910:-910));}
    return 0;
}
static int ground_fall(Tr3Home *h,int distance,int threshold,int backwards){
    if(distance<=threshold || h->water==4)return 0;
    set_anim(h,backwards?93:34,-1);h->goal=h->state;h->gravity=1;h->fall=0;return 1;
}
static int ground_collision(Tr3Home *h,unsigned keys,int angle,int old_x,int old_y,int old_z,int old_state,int old_animation,int old_frame){
    int state=h->state;
    if(state!=0 && state!=1 && state!=2 && state!=5 && state!=6 && state!=7 && state!=12 && state!=14 && state!=16 && state!=20 && state!=21 && state!=22 && state!=23 && state!=24 && state!=32 && state!=45 && state!=65 && state!=73)return 0;
    HomeContact c={0};c.radius=100;c.positive=384;c.negative=-384;c.flags=5;
    c.old[0]=old_x;c.old[1]=old_y;c.old[2]=old_z;c.old_state=(int16_t)old_state;c.old_animation=(int16_t)old_animation;c.old_frame=(int16_t)old_frame;
    c.facing=(int16_t)(h->yaw+(state==5 || state==16 || state==23 || state==32?32768:state==21?16384:state==22?-16384:0));
    h->motion_angle=c.facing;h->motion_valid=1;
    if(state==0)c.flags=13;
    if(state==1 || state==65 || state==73){c.positive=32512;c.flags=1;}
    if(state==5){c.positive=32512;c.flags=4;}
    if(state==21 || state==22){c.positive=128;c.negative=-128;}
    if(state==24 || state==32){c.positive=32512;c.negative=-512;c.flags=0;}
    if(state==23 || state==45){c.positive=32512;c.flags=1;}
    if(h->water==4 && (state==16 || state==21 || state==22))c.positive=32512;
    if(state==14 && h->gravity){
        const uint8_t *a=anim(h);int acceleration=tr3_i32(a+12);
        int64_t velocity=tr3_i32(a+8)+(int64_t)acceleration*(h->frame-tr3_u16(a+16));
        h->speed+=(velocity>>16)-((velocity-acceleration)>>16);
        h->fall+=h->fall<128?6:1;h->y+=h->fall;
    }else h->speed=animation_speed(h);
    if(state!=1 && state!=65 && state!=73 && state!=12 && state!=24 && state!=32)h->gravity=h->fall=0;
    h->x+=(h->speed*sine(angle))>>14;h->z+=(h->speed*sine(angle+16384))>>14;
    home_contact(h,&c,h->x,h->y,h->z,h->room,762);
    if(state==12){ground_shift(h,&c);if(c.mid.floor> -256 && c.mid.floor<256)h->y+=c.mid.floor;return 1;}
    if(c.type==8 || c.type==32){
        h->x=old_x;h->y=old_y;h->z=old_z;set_anim(h,11,-1);h->goal=2;h->speed=h->fall=h->gravity=0;return 1;
    }
    /* RollCollision / Roll2Collision 442e60 / 442f00 shift away from a
       wall without requesting stop or replacing the roll animation. */
    if(state==23 || state==45){
        if(ground_slide(h,&c))return 1;
        if(state==23 && c.mid.floor>200){set_anim(h,93,-1);h->goal=29;h->gravity=1;h->fall=0;return 1;}
        if(state==45 && ground_fall(h,c.mid.floor,384,0))return 1;
        ground_shift(h,&c);h->y+=c.mid.floor;return 1;
    }
    if((state==0 || state==1 || state==65 || state==73) && (keys&TR3_ACTION) && c.type==1 && !c.hit_static &&
       (ground_vault_contact(h,h->x,h->z,&c) || ladder_mount(h,h->x,h->z))){if(h->animation==26)h->speed=animation_speed(h);return 1;}
    if(state==6 || state==7){
        if(ground_fall(h,c.mid.floor,100,0) || ground_slide(h,&c))return 1;
    }else if(state==2 || state==14 || state==20){
        if(ground_fall(h,c.mid.floor,384,0) || ground_slide(h,&c))return 1;
        ground_shift(h,&c);
    }else{
        if(state==5 && (ground_fall(h,c.mid.floor,200,1) || ground_slide(h,&c)))return 1;
        if(ground_deflect(h,&c)){
            int frame=h->frame;
            if(state==0 && frame>=22 && frame<=57){int st=h->state;set_anim(h,frame>=29 && frame<=47?3:2,-1);h->state=st;}
            else if(state==1 || state==65 || state==73){
                h->roll=0;
                int facing=(h->yaw+8192)&0xc000;
                int fx=h->x+((256*sine(facing))>>14),fz=h->z+((256*sine(facing+16384))>>14);
                Sector wall=actor_sector(h,fx,h->y-640,fz);
                int solid=wall.floor==-32512 || wall.floor<=h->y-640 || wall.ceiling>=h->y-640;
                if(state==65)solid=(c.front.type==0 || c.front.type==4) && c.front.floor< -640;
                if(h->animation!=6 && solid){
                    h->state=12;
                    if(state==73 || (frame>=0 && frame<=21)){set_anim(h,state==73 || frame<=9?53:54,-1);h->state=12;return 1;}
                }
                ground_stop(h,&c,keys);
            }else ground_stop(h,&c,keys);
        }
        if(state==24 || state==32){
            if(ground_fall(h,c.mid.floor,200,h->state!=24))return 1;
            ground_slide(h,&c);h->y+=c.mid.floor;
            if(abs(c.tilt_x)<=2 && abs(c.tilt_z)<=2)h->goal=2;
            return 1;
        }
        if(state!=5 && state!=65 && ground_fall(h,c.mid.floor,384,0))return 1;
        int frame=h->frame,st=h->state;
        if(state==0 && c.mid.floor>128)set_anim(h,frame>=28 && frame<=45?59:60,-1);
        if(state==0 && c.mid.floor>=-384 && c.mid.floor< -128)set_anim(h,frame>=27 && frame<=44?58:57,-1);
        if((state==1 || state==65 || state==73) && c.mid.floor>=-384 && c.mid.floor< -128)set_anim(h,frame>=3 && frame<=14?56:55,-1);
        if(state==16 && c.mid.floor>128 && c.mid.floor<384)set_anim(h,frame>=964 && frame<=993?62:61,-1);
        h->state=st;
        if(state!=5 && state!=65 && ground_slide(h,&c))return 1;
    }
    int swamp=(h->level->rooms[h->room].flags&128)!=0;
    if((state==1 || state==65 || state==73) && c.mid.floor>=50 && !swamp)h->y+=50;
    else if(swamp && c.mid.floor>=0 && state!=0 && state!=5 && state!=21 && state!=22){if(c.mid.floor)h->y+=2;}
    else h->y+=c.mid.floor;
    return 1;
}
