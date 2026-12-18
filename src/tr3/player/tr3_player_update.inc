static int crawl_collision(Tr3Home *h,int angle,int old_x,int old_y,int old_z){
    int state=h->state;if(state!=71 && state!=72 && state!=81 && state!=86 && state!=84 && state!=85)return 0;
    h->speed=animation_speed(h);h->x+=(h->speed*sine(angle))>>14;h->z+=(h->speed*sine(angle+16384))>>14;
    if(state==84 || state==85)return 1;
    h->gravity=h->fall=0;
    HomeContact c={0};c.radius=state==86?250:200;c.positive=state==71 || state==72?384:255;c.negative=-c.positive;c.ceiling=state==71 || state==72?0:400;c.flags=state==71 || state==72?1:5;
    c.facing=(int16_t)(h->yaw+(state==86?32768:0));c.old[0]=old_x;c.old[1]=old_y;c.old[2]=old_z;
    home_contact(h,&c,h->x,h->y,h->z,h->room,400);
    h->motion_angle=c.facing;h->motion_valid=1;
    if(state!=71 && state!=72){
        if(c.type==1 || c.type==16){
            ground_shift(h,&c);h->speed=0;h->state=h->goal=80;
            if(h->animation!=263)set_anim(h,263,-1);
            return 1;
        }
        if(c.type==2 || c.type==4){ground_shift(h,&c);h->yaw=(int16_t)(h->yaw+(c.type==2?364:-364));}
    }
    if(ground_fall(h,c.mid.floor,384,0) || ground_slide(h,&c)){h->hands_busy=0;return 1;}
    ground_shift(h,&c);h->y+=c.mid.floor;
    if(state==86)h->motion_angle=h->yaw;
    return 1;
}
static void move_lara(Tr3Home *h,unsigned keys){
    if(h->level->home_world && ((HomeWorld *)h->level->home_world)->shiva_lara_extra){
        HomeWorld *w=h->level->home_world;camera_control(h);
        if(w->shiva_lara_extra>=2 && h->state==0){
            /* extra state 0, 441ca0: restore standing and release the hands. */
            set_anim(h,103,-1);h->state=h->goal=2;h->hands_busy=0;
            w->shiva_lara_extra=0;w->pistols.status=0;
        }
        advance(h);if(w->shiva_lara_extra==1)h->health=h->air=-1;camera(h,0);return;
    }
    int old_x=h->x,old_y=h->y,old_z=h->z;
    int death_height=h->level->home_world?tr3_death_height(((HomeWorld *)h->level->home_world)->campaign_level):0;
    if(death_height && h->y>=death_height)h->health=-1;
    if(h->health<=0)h->health=-1; /* LaraControl 44cd3a. */
    if((keys&3)==3)keys|=TR3_ROLL;
    if((keys&12)==12)keys&=~12u;
    if((keys&TR3_WALK) && !(keys&(TR3_FORWARD|TR3_BACK))){
        if(keys&TR3_LEFT)keys=(keys&~TR3_LEFT)|TR3_STEP_LEFT;
        else if(keys&TR3_RIGHT)keys=(keys&~TR3_RIGHT)|TR3_STEP_RIGHT;
    }
    if(water_step(h,keys)){h->motion_valid=0;camera(h,0);return;}
    if(climb_step(h,keys)){if(h->state!=3)h->motion_valid=0;camera(h,0);return;}
    int direction=((keys&TR3_RIGHT)!=0)-((keys&TR3_LEFT)!=0);
    int forward=keys&TR3_FORWARD,walk=keys&TR3_WALK;
    int goal=2,turn=direction,limit=728,lean=0;
    int backward=keys&TR3_BACK;
    if(h->state!=73 && h->sprint_energy<120)h->sprint_energy++;
    if((keys&TR3_ROLL) && (h->state==1 || h->state==2)){
        set_anim(h,146,-1);h->frame+=2;h->goal=2;
    }
    /* State handlers run before the common 364-unit turn damping in 43e800.
       The active animation state governs steering even during a gait change. */
    switch(h->state){
    case 65:
        goal=forward?(h->water==4?65:1):2;lean=direction;limit=1456;break;
    case 0: case 1:
        goal=forward?(walk?0:1):2;
        if(h->state==1 && h->health<=0){goal=8;turn=0;break;}
        if(h->state==1){
            limit=1456;lean=direction;
            if(h->animation==6)h->run_jump=0;
            else if(h->animation!=0 || h->frame==4)h->run_jump=1;
            if((keys&TR3_JUMP) && h->run_jump)goal=3;
            if((keys&TR3_CROUCH))goal=2;
            if((keys&TR3_SPRINT) && h->sprint_energy==120)goal=73;
        }
        break;
    case 73:
        if(!h->sprint_energy || !(keys&TR3_SPRINT)){turn=0;goal=1;break;}
        h->sprint_energy--;
        lean=direction;
        goal=keys&TR3_CROUCH?2:keys&TR3_JUMP?74:forward?(walk?0:73):direction?h->goal:2;
        break;
    case 24: case 32:
        turn=0;goal=h->goal;
        if((keys&TR3_JUMP) && (h->state==24?!backward:!forward))goal=h->state==24?3:25;
        break;
    case 5:
        limit=1092;break;
    case 16:
        goal=backward && (walk || h->water==4)?16:2;break;
    case 21: case 22:
        goal=h->health>0 && (keys&(h->state==21?TR3_STEP_RIGHT:TR3_STEP_LEFT))?h->goal:2;
        break;
    case 6: case 7:
        /* 441100 / 4411a0 keep turns slow in wading water and resume
           wading, not running, when Forward interrupts the turn. */
        turn=h->state==6?1:-1;limit=walk || h->water==4?728:32767;
        if(forward)goal=h->water==4?65:walk?0:1;
        else if(direction==turn)goal=!walk && h->water!=4 && (h->turn+turn*409)*turn>728?20:h->state;
        break;
    case 20:
        turn=h->turn<0?-1:1;
        h->turn=turn*1456;goal=direction==turn?20:2;turn=0;
        break;
    case 2:
        if(h->health<=0){goal=8;turn=0;break;}
        if((keys&TR3_CROUCH) && h->water!=4){goal=71;turn=0;}
        else if(keys&TR3_JUMP){goal=15;turn=0;}
        else if(keys&(TR3_STEP_LEFT|TR3_STEP_RIGHT)){
            int left=keys&TR3_STEP_LEFT,a=h->yaw+(left?-16384:16384);
            Sector next=actor_sector(h,h->x+((148*sine(a))>>14),h->y-381,h->z+((148*sine(a+16384))>>14));
            if(abs(next.floor-h->y)<128 && h->y-next.ceiling>=762 && next.type!=2)goal=left?22:21;
            turn=0;
        }
        else if(forward){
            int x=h->x+((104*sine(h->yaw))>>14),z=h->z+((104*sine(h->yaw+16384))>>14);
            Sector next=actor_sector(h,x,h->y-762,z);
            if((next.type==2 && next.floor<h->y) || next.ceiling>h->y-762 || (h->water==4 && abs(next.floor-h->y)>=383)){
                goal=2;turn=0;
                if(h->water==4 && (keys&TR3_ACTION) && ground_vault(h,h->x,h->z))goal=h->goal;
            }
            else{goal=h->water==4?65:walk?0:((keys&TR3_SPRINT) && h->sprint_energy==120)?73:1;if(!walk){limit=1456;lean=direction;}}
        }else if(backward){
            int x=h->x+((104*sine(h->yaw+32768))>>14),z=h->z+((104*sine(h->yaw+49152))>>14);
            Sector next=actor_sector(h,x,h->y-762,z);int difference=next.floor==-32512?-32512:next.floor-h->y;
            goal=walk || h->water==4?(difference> -383 && difference<383 && next.type!=2?16:2):(difference> -383?5:2);
            if(!walk)turn=0;
        }
        else{goal=direction>0?6:direction<0?7:2;turn=0;}
        break;
    case 15:{
        turn=0;goal=h->goal;
        const unsigned inputs[]={TR3_FORWARD,TR3_LEFT,TR3_RIGHT,TR3_BACK};
        const int offsets[]={0,-16384,16384,32768},states[]={3,27,26,25};
        for(int i=0;i<4;i++)if(keys&inputs[i]){
            int a=h->yaw+offsets[i];
            Sector test=actor_sector(h,h->x+((256*sine(a))>>14),h->y-381,h->z+((256*sine(a+16384))>>14));
            if(test.floor-h->y>=-384){goal=states[i];break;}
        }
        break;
    }
    case 3:
        limit=546;goal=h->goal;
        if(goal==52 || goal==11)goal=3;
        if(goal!=8 && goal!=2 && goal!=1){
            if((keys&TR3_ACTION) && !h->hands_busy)goal=11;
            if((keys&TR3_ROLL) || backward)goal=68;
            if(walk && !h->hands_busy)goal=52;
            if(h->fall>131)goal=9;
        }
        break;
    case 52:
        turn=0;goal=h->fall>131 && h->goal!=35?53:h->goal;break;
    case 53:
        turn=0;goal=(keys&TR3_ROLL) && h->goal==53?68:h->goal;
        h->speed=h->speed*95/100;break;
    case 71: case 72:
        turn=0;goal=h->goal;
        if(!h->hands_busy && (forward || backward) && h->frame>tr3_u16(h->level->animations.data+222*32+16)+10)goal=80;
        break;
    case 29:
        /* 441730: falling backwards can request reach while Action is held. */
        turn=0;goal=h->fall>131?9:h->goal;
        if((keys&TR3_ACTION) && !h->hands_busy)goal=11;
        break;
    case 80:
        if(h->animation==258)h->hands_busy=1;
        turn=0;goal=h->goal;break;
    case 74:
        turn=0;goal=h->goal;break;
    case 81: case 86:
        limit=546;
        {int continuing=h->state==81?(((keys&TR3_CROUCH) || h->keep_crouched) && forward):backward;
        goal=continuing?h->goal:80;
        if(!continuing)turn=0;
        else if(h->state==86)turn=-turn;
        break;}
    case 84: case 85:{
        int sign=h->state==84?-1:1;
        h->yaw=(int16_t)(h->yaw+sign*273);
        goal=direction==sign?h->goal:80;turn=0;break;
    }
    case 9:
        h->speed=h->speed*95/100;turn=0;goal=h->goal;break;
    case 11:
        turn=0;goal=h->fall>131?9:h->goal;break;
    case 14: /* Original splat control is a no-op; preserve the landing goal. */
    case 39: /* Pickup control 441870 preserves its return goal. */
        turn=0;goal=h->goal;break;
    case 25: case 26: case 27:
        turn=0;goal=h->goal;
        if(h->fall>131)goal=9;
        else if(h->state==25 && goal==1)goal=2;
        else if(goal!=2 && (keys&(h->state==25?(TR3_FORWARD|TR3_ROLL):h->state==26?TR3_LEFT:TR3_RIGHT)))goal=68;
        break;
    case 28:
        turn=0;goal=h->fall>131?9:h->goal;break;
    case 36: case 37: case 42: case 43: case 46: case 67:
    case 8: case 87: case 88:
    case 19: case 54:
        turn=0;goal=h->goal;break;
    case 10:
        goal=h->goal;turn=0;
        if(direction<0 || (keys&TR3_STEP_LEFT))goal=30;
        else if(direction>0 || (keys&TR3_STEP_RIGHT))goal=31;
        break;
    case 38:
        turn=0;goal=keys&TR3_ACTION?h->goal:2;break;
    case 70:
        turn=0;goal=h->goal;
        if(!(keys&TR3_ACTION)){h->goal=3;advance(h);h->gravity=1;h->speed=100;h->fall=40;goal=h->goal;}
        break;
    case 30: case 31:
        turn=0;
        goal=(keys&(h->state==30?(TR3_LEFT|TR3_STEP_LEFT):(TR3_RIGHT|TR3_STEP_RIGHT)))?h->state:10;
        break;
    default:
        turn=0;break;
    }
    if(turn){
        h->turn+=turn*409;
        if(turn>0 && h->turn>limit)h->turn=limit;
        if(turn<0 && h->turn< -limit)h->turn=-limit;
    }
    if(abs(h->turn)<=364)h->turn=0;
    else h->turn+=h->turn>0?-364:364;
    h->roll+=lean*273;
    int max_roll=h->state==73?2912:2002;
    if(h->roll>max_roll)h->roll=max_roll;
    if(h->roll< -max_roll)h->roll=-max_roll;
    if(abs(h->roll)<=182)h->roll=0;
    else h->roll+=h->roll>0?-182:182;
    int offset=h->state==5 || h->state==16?32768:h->state==21?16384:h->state==22?-16384:0;
    int jump_state=h->state==15?goal:h->state;
    if(jump_state==25)offset=32768;
    if(jump_state==26)offset=16384;
    if(jump_state==27)offset=-16384;
    int travel_angle=h->yaw+offset;
    if(h->state==28 && h->drop_angle)travel_angle+=h->drop_angle;
    h->drop_angle=0;
    if(h->state==23 || h->state==29 || h->state==32)travel_angle=h->yaw+32768;
    if(h->state==30)travel_angle=h->yaw-16384;
    if(h->state==31)travel_angle=h->yaw+16384;
    if(h->state==9 || h->deflected)travel_angle=h->fall_angle;
    if(h->motion_valid)travel_angle=h->motion_angle;
    h->motion_valid=0;
    h->deflected=0;
    h->yaw=(int16_t)(h->yaw+h->turn);
    int old_state=h->state,old_animation=h->animation,old_frame=h->frame;
    h->goal=goal;advance(h);
    if(h->state==9 && old_state!=9)h->fall_angle=travel_angle;
    int crawl_idle_collision=h->state==80;
    if(crawl_idle_collision){
        h->speed=animation_speed(h);
        h->x+=(h->speed*sine(travel_angle))>>14;h->z+=(h->speed*sine(travel_angle+16384))>>14;
    }
    if(h->state==71 || h->state==72 || (h->state==80 && h->goal!=88)){
        HomeContact crouch={0};crouch.radius=200;crouch.positive=h->state!=80?384:255;crouch.negative=-crouch.positive;crouch.ceiling=h->state!=80?0:400;crouch.flags=h->state!=80?1:5;crouch.facing=(int16_t)h->yaw;
        crouch.old[0]=old_x;crouch.old[1]=old_y;crouch.old[2]=old_z;
        home_contact(h,&crouch,h->x,h->y,h->z,h->room,400);
        if(crawl_idle_collision){
            h->gravity=h->fall=0;h->motion_angle=h->yaw;h->motion_valid=1;
            if(ground_fall(h,crouch.mid.floor,384,0)){h->hands_busy=0;camera(h,0);return;}
            ground_shift(h,&crouch);h->y+=crouch.mid.floor;
        }
        h->keep_crouched=crouch.mid.ceiling>=-362;
        int duck=((keys&TR3_CROUCH) && h->water!=4) || h->keep_crouched;
        if(!duck && (h->state==80 || h->animation==222))h->goal=h->state==80?71:2;
        else if(h->state==80 && (h->animation==263 || h->animation==264)){
            int distance=backward?-300:256;
            Sector next=actor_sector(h,h->x+((distance*sine(h->yaw))>>14),h->y-200,
                                     h->z+((distance*sine(h->yaw+16384))>>14));
            if((forward || backward) && abs(next.floor-h->y)<255 && next.floor-next.ceiling>=400)
                h->goal=forward?81:86;
            else if(backward && (keys&TR3_ACTION) && next.floor-h->y>768){
                int bx=h->x-((300*sine(h->yaw))>>14),bz=h->z-((300*sine(h->yaw+16384))>>14),dx,dz;
                Sector ceiling=actor_sector(h,bx,h->y-762,bz);
                if(ceiling.ceiling-(h->y-762)<=256 && !static_contact(h,ceiling.room,bx,bz,512,&dx,&dz)){
                    int face=(int16_t)((h->yaw+8192)&0xc000);
                    h->yaw=face;h->goal=88;
                    if(face==0)h->z=(h->z&~1023)+225;
                    else if(face==-32768)h->z=(h->z|1023)-225;
                    else if(face==16384)h->x=(h->x&~1023)+225;
                    else h->x=(h->x|1023)-225;
                }
            }
            else if(direction && !(forward || backward)){
                set_anim(h,direction<0?269:270,-1);h->goal=h->state;
            }
        }
    }
    if(crawl_idle_collision){Sector room=actor_sector(h,h->x,h->y-381,h->z);if(room.room>=0)h->room=room.room;camera(h,0);return;}
    if(h->state==88){
        h->speed=animation_speed(h);
        h->x+=(h->speed*sine(travel_angle))>>14;h->z+=(h->speed*sine(travel_angle+16384))>>14;
        if(h->animation==302){
            h->fall=512;h->y|=255;
            HomeContact c={0};c.radius=100;c.positive=32512;c.negative=-384;c.ceiling=192;c.facing=(int16_t)h->yaw;
            c.old[0]=old_x;c.old[1]=old_y;c.old[2]=old_z;
            home_contact(h,&c,h->x,h->y,h->z,h->room,870);
            int distance=c.front.floor-frame_bound(h,4);
            int catches=((distance>=0 && distance+h->fall<=0) || (distance<=0 && distance+h->fall>=0)) && abs(c.left2.floor-c.right2.floor)<60;
            int face=(int16_t)((h->yaw+8192)&0xc000);
            if(catches && abs((int16_t)(h->yaw-face))<=6370){
                int ledge=h->y+c.front.floor;
                set_anim(h,96,-1);h->goal=10;h->y=ledge-frame_bound(h,4);h->ledge=ledge;
                h->x+=c.shift[0];h->z+=c.shift[2];h->yaw=face;h->gravity=1;h->speed=2;h->fall=1;h->hands_busy=1;
            }
        }
        Sector room=actor_sector(h,h->x,h->y-381,h->z);if(room.room>=0)h->room=room.room;
        camera(h,0);return;
    }
    if(h->state==8){
        h->speed=animation_speed(h);
        h->x+=(h->speed*sine(travel_angle))>>14;h->z+=(h->speed*sine(travel_angle+16384))>>14;
        HomeContact death={0};death.radius=400;death.positive=384;death.negative=-384;
        death.old[0]=old_x;death.old[1]=old_y;death.old[2]=old_z;death.facing=(int16_t)h->yaw;
        home_contact(h,&death,h->x,h->y,h->z,h->room,762);
        h->x+=death.shift[0];h->y+=death.shift[1]+death.mid.floor;h->z+=death.shift[2];
        h->health=h->air=-1;camera(h,0);return;
    }
    if(h->state==19 || h->state==54 || h->state==87 || h->state==70){
        /* 442e40 samples collision during a climb. Animation commands own the root. */
        h->speed=animation_speed(h);
        h->x+=(h->speed*sine(travel_angle))>>14;h->z+=(h->speed*sine(travel_angle+16384))>>14;
        if(h->state==87){Sector room=actor_sector(h,h->x,h->y-381,h->z);if(room.room>=0)h->room=room.room;}
        camera(h,0);return;
    }
    if((old_state==19 || old_state==54) && h->state==2){
        Sector shelf=actor_sector(h,h->x,h->y-381,h->z);
        if(shelf.floor>shelf.ceiling){h->y=shelf.floor;h->room=shelf.room;}
    }
    if(h->state==10 || h->state==30 || h->state==31){
        int speed=animation_speed(h);
        if(h->can_climb){
            /* The first hang frame after a running catch still integrates
               AnimateLara's gravity before HangCollision clears it. */
            if(h->gravity){speed=h->speed;h->fall+=h->fall<128?6:1;h->y+=h->fall;}
            h->x+=(speed*sine(travel_angle))>>14;h->z+=(speed*sine(travel_angle+16384))>>14;
            int face=(int16_t)((h->yaw+8192)&0xc000);
            h->x+=(4*sine(face))>>14;h->z+=(4*sine(face+16384))>>14;
            HomeContact c={0};c.radius=100;c.positive=32512;c.negative=-384;c.facing=(int16_t)h->yaw;
            home_contact(h,&c,h->x,h->y,h->z,h->room,762);
            if(!(keys&TR3_ACTION) || h->health<=0){
                set_anim(h,34,-1);h->goal=3;h->y+=256;h->gravity=1;h->speed=2;h->fall=1;h->hands_busy=0;
                h->motion_angle=(int16_t)(h->yaw+(h->state==30?-16384:h->state==31?16384:0));h->motion_valid=1;
                camera(h,0);return;
            }
            if(face==0 || face==-32768)h->z+=c.shift[2];else h->x+=c.shift[0];
            int shift=0,top=frame_bound(h,4),height=frame_bound(h,6)-top;
            int valid=ladder_test(h,100,top,height,&shift) && ladder_test(h,-100,top,height,&shift);
            int center=valid?ladder_test(h,0,top,height,&shift):0;
            if(!center){h->x=old_x;h->y=old_y;h->z=old_z;set_anim(h,96,-1);h->frame+=21;h->goal=10;}
            else{
                if(center!=1)h->y+=shift;
                if(h->animation==96 && h->frame==tr3_u16(anim(h)+16)+21 && ladder_stance(h))h->goal=56;
            }
            /* HangCollision 4426b0: pull onto a shelf, or reposition the
               hands upward/downward before trying the climb stance again. */
            if(h->state==10 && h->goal==10){
                int shelf=c.front.floor> -850 && c.front.floor< -650 && !c.hit_static;
                if(forward && shelf && c.front.floor>=c.front.ceiling && c.left2.floor>=c.left2.ceiling && c.right2.floor>=c.right2.ceiling)h->goal=walk?54:19;
                else if(forward && h->animation==96 && h->frame==tr3_u16(anim(h)+16)+21 && c.mid.ceiling<=-256){set_anim(h,187,-1);h->goal=10;}
                else if((keys&(TR3_FORWARD|TR3_CROUCH)) && shelf && c.front.floor-c.front.ceiling>=-256 && c.left2.floor-c.left2.ceiling>=-256 && c.right2.floor-c.right2.ceiling>=-256)h->goal=87;
                else if(h->animation==96 && h->frame==tr3_u16(anim(h)+16)+21){
                    if(backward){set_anim(h,188,-1);h->goal=10;}
                }
            }
            h->ledge=h->y+frame_bound(h,4);h->speed=speed;h->gravity=h->fall=0;
            h->motion_angle=(int16_t)(h->yaw+(h->state==30?-16384:h->state==31?16384:0));h->motion_valid=1;
            h->ladder_side=(int16_t)(h->motion_angle-h->yaw);
            camera(h,0);return;
        }
        if((h->state==30 || h->state==31) && !h->can_climb){
            int shimmy_side=h->state==30?-16384:16384;
            h->x+=(speed*sine(travel_angle))>>14;h->z+=(speed*sine(travel_angle+16384))>>14;
            HomeContact c={0};c.radius=100;c.positive=32512;c.negative=-32512;
            c.old[0]=old_x;c.old[1]=old_y;c.old[2]=old_z;
            c.facing=(int16_t)(h->yaw+(h->state==30?-16384:16384));
            home_contact(h,&c,h->x,h->y,h->z,h->room,762);
            int blocked=c.front.floor<200;
            int face=(int16_t)((h->yaw+8192)&0xc000);
            h->x+=(4*sine(face))>>14;h->z+=(4*sine(face+16384))>>14;
            c.facing=(int16_t)h->yaw;c.negative=-384;
            home_contact(h,&c,h->x,h->y,h->z,h->room,762);
            if(!(keys&TR3_ACTION) || h->health<=0 || c.front.floor>0){
                set_anim(h,28,-1);h->frame+=9;h->goal=28;h->y+=frame_bound(h,6);
                h->x+=c.shift[0];h->z+=c.shift[2];h->gravity=1;h->speed=2;h->fall=1;h->hands_busy=0;
                h->motion_angle=(int16_t)(h->yaw+shimmy_side);h->motion_valid=1;camera(h,0);return;
            }
            int dy=c.front.floor-frame_bound(h,4);
            if(abs(c.left2.floor-c.right2.floor)>=60 || c.mid.ceiling>=0 || c.type!=1 || blocked || c.hit_static || abs(dy)>60){
                h->x=old_x;h->y=old_y;h->z=old_z;
                set_anim(h,96,-1);h->frame+=21;h->goal=10;
            }else{
                if(face==0 || face==-32768)h->z+=c.shift[2];else h->x+=c.shift[0];
                h->y+=dy;h->ledge=h->y+frame_bound(h,4);
            }
            h->motion_angle=(int16_t)(h->yaw+shimmy_side);h->motion_valid=1;
            h->speed=speed;h->gravity=h->fall=0;camera(h,0);return;
        }
        if(!(keys&TR3_ACTION)){
            set_anim(h,28,-1);h->frame+=9;h->goal=28;h->y+=frame_bound(h,6);
            h->gravity=1;h->speed=2;h->fall=1;h->hands_busy=0;
        }else{
            Sector head=actor_sector(h,h->x,h->y-762,h->z);
            int dx,dz;
            int obstructed=static_contact(h,head.room,h->x,h->z,762,&dx,&dz);
            if(h->can_climb && h->state==10){
                int facing=(int16_t)((h->yaw+8192)&0xc000);
                int sx=sine(facing)/16384,sz=sine(facing+16384)/16384;
                if(sx)h->x=(h->x&~1023)+(sx>0?923:101);
                if(sz)h->z=(h->z&~1023)+(sz>0?923:101);
            }else if(!h->gravity && !obstructed)h->y=h->ledge-frame_bound(h,4);
            h->speed=h->gravity?2:speed;h->gravity=h->fall=0;
            if(h->state==10 && h->can_climb && h->animation==96 && h->frame==tr3_u16(anim(h)+16)+21 && ladder_stance(h))h->goal=56;
            /* A climbable wall owns the hang-to-ladder transition. Its sector
               floor is not a ledge Lara may pull through (gym's middle frame). */
            if(h->state==10 && !h->can_climb && h->goal==10 && forward && !obstructed && h->ledge-h->y> -850 && h->ledge-h->y< -650){
                int facing=(h->yaw+8192)&0xc000;
                Sector shelf=actor_sector(h,h->x+((256*sine(facing))>>14),h->y-381,
                                    h->z+((256*sine(facing+16384))>>14));
                if(shelf.floor-shelf.ceiling>=762)h->goal=walk?54:19;
            }
            /* HangCollision 442787: a 512-high opening admits the crouched
               pull-up (87), with clearance checked at all three front probes. */
            if(h->state==10 && h->goal==10 && (keys&(TR3_FORWARD|TR3_CROUCH)) && !obstructed){
                HomeContact c={0};c.radius=100;c.positive=32512;c.negative=-384;c.facing=(int16_t)h->yaw;
                int facing=(int16_t)((h->yaw+8192)&0xc000);
                home_contact(h,&c,h->x+((4*sine(facing))>>14),h->y,h->z+((4*sine(facing+16384))>>14),h->room,762);
                if(c.front.floor> -850 && c.front.floor< -650 && !c.hit_static &&
                   c.front.floor-c.front.ceiling>=-256 && c.left2.floor-c.left2.ceiling>=-256 && c.right2.floor-c.right2.ceiling>=-256)h->goal=87;
            }
        }
        camera(h,0);return;
    }
    if((h->gravity && h->state!=14) || h->state==3 || h->state==11 || h->state==74 || (h->state>=25 && h->state<=28)){
        jump_motion(h,keys,travel_angle,old_x,old_y,old_z);camera(h,0);return;
    }
    if(crawl_collision(h,travel_angle,old_x,old_y,old_z) || ground_collision(h,keys,travel_angle,old_x,old_y,old_z,old_state,old_animation,old_frame)){
        Sector room=actor_sector(h,h->x,h->y-381,h->z);if(room.room>=0)h->room=room.room;
        camera(h,0);return;
    }
    int speed=h->speed=animation_speed(h);
    int dx=(speed*sine(travel_angle))>>14,dz=(speed*sine(travel_angle+16384))>>14;
    if(dx || dz){
        int x=h->x+dx,z=h->z+dz;
        int fx=x+((100*sine(travel_angle))>>14),fz=z+((100*sine(travel_angle+16384))>>14);
        Sector front=actor_sector(h,fx,h->y-381,fz);
        if((keys&TR3_ACTION) && (h->state==0 || h->state==1 || h->state==65) && (ground_vault(h,x,z) || ladder_mount(h,x,z))){
            camera(h,0);return;
        }
        if((!h->can_climb && (keys&TR3_ACTION) && ladder_face(h,x,h->y-381,z) && front.floor<h->y-384) ||
           (front.floor==-32512 && (h->state==0 || h->state==1)) ||
           (h->state==0 && front.floor-h->y>384)){
            solid_wall(h,x,z,fx,fz);
            Sector at=actor_sector(h,h->x,h->y-381,h->z);if(at.room>=0)h->room=at.room;
            if(h->animation==11 && (old_state==2 || old_state==6 || old_state==7 || old_state==20)){
                set_anim(h,old_animation,old_frame);h->state=old_state;
                h->goal=direction<0?7:direction>0?6:2;
                advance(h);
            }
        }else if(open_ground(h,x,z,1) && open_ground(h,fx,fz,0)){
            Sector s=actor_sector(h,x,h->y-381,z);
            int change=s.floor-h->y;
            if(change>384 && (h->state==1 || h->state==5 || h->state==73 || h->state==23 || h->state==45)){
                set_anim(h,h->state==5 || h->state==23?93:34,-1);
                h->goal=h->state;h->fall=0;h->gravity=1;h->x=x;h->z=z;h->room=s.room;
                camera(h,0);return;
            }
            if(change<=-128 && h->state==0)set_anim(h,h->frame>=27 && h->frame<=44?58:57,-1);
            if(change>128 && h->state==0)set_anim(h,h->frame>=28 && h->frame<=45?59:60,-1);
            /* 442abc: backward step-down chooses the original leading foot. */
            if(change>128 && change<384 && h->state==16)set_anim(h,h->frame>=964 && h->frame<=993?62:61,-1);
            if(change< -128 && h->state==1)set_anim(h,h->frame>=3 && h->frame<=14?56:55,-1);
            h->x=x;h->z=z;h->y+=h->state==1 && change>50?50:change;
            h->room=actor_sector(h,x,h->y-381,z).room;
        }else{set_anim(h,11,-1);h->goal=2;}
    }else if(h->state==1 || h->state==2 || h->state==14){
        Sector s=actor_sector(h,h->x,h->y-381,h->z);
        int change=s.floor-h->y;
        if(change>384){
            set_anim(h,34,-1);h->goal=3;h->gravity=1;h->fall=0;if(s.room>=0)h->room=s.room;
        }
        if(change>0 && change<=384)h->y+=h->state==1 && change>50?50:change;
    }
    if(h->state==0 || h->state==1 || h->state==2 || h->state==24 || h->state==32){
        Sector s=actor_sector(h,h->x,h->y-381,h->z);
        if(abs(s.tilt_x)>2 || abs(s.tilt_z)>2){
            int downhill=abs(s.tilt_z)>abs(s.tilt_x)?(s.tilt_z>0?-32768:0):(s.tilt_x>0?-16384:16384);
            int backwards=abs((int16_t)(downhill-h->yaw))>16384;
            int facing=(int16_t)(downhill+(backwards?32768:0));
            if(h->yaw!=facing || h->state!=(backwards?32:24)){
                set_anim(h,backwards?104:70,-1);h->yaw=facing;h->goal=h->state;
            }
        }else if(h->state==24 || h->state==32)h->goal=2;
    }
    camera(h,0);
}

