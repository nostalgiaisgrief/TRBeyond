/* Landing damage, original 444c20: quadratic over the final 14 speed units. */
static int land_damage(Tr3Home *h){
    int excess=h->fall-140;
    if(excess<=0)return 0;
    if(excess>14)h->health=-1;
    else if(excess>0)h->health-=1000*excess*excess/196;
    return h->health<=0;
}
/* LaraTestHangJump / JumpUp and EdgeCatch: 43e4e0, 440b90, 444ee0. */
static int jump_catch(Tr3Home *h,HomeContact *c,unsigned keys,int vertical){
    if(!(keys&TR3_ACTION) || h->hands_busy || c->hit_static)return 0;
    Sector here=actor_sector(h,h->x,h->y,h->z);
    if(here.monkey && c->type==8){
        set_anim(h,vertical?233:150,-1);h->state=h->goal=75;
        h->speed=h->fall=h->gravity=0;h->hands_busy=1;
        if(vertical)h->y=here.ceiling+704;
        else h->head_yaw=h->head_pitch=h->torso_yaw=h->torso_pitch=0;
        return 1;
    }
    if(c->type!=1 || c->mid.ceiling> -384 || (!vertical && c->mid.floor<200))return 0;
    int top=frame_bound(h,4),distance=c->front.floor-top,hands=h->y+top;
    int crossing=(distance>=0 && distance+h->fall<=0) || (distance<=0 && distance+h->fall>=0);
    int edge=crossing?(abs(c->left2.floor-c->right2.floor)<60?1:0):
        ((hands>>8)!=((hands+h->fall)>>8)?-1:0);
    if(!edge)return 0;
    int ledge=(h->fall>0?hands+h->fall:hands)&~255;
    int face=(int16_t)((h->yaw+8192)&0xc000);
    if(edge<0){
        if(!h->can_climb || h->fall<0)return 0;
        if(face==0 || face==-32768)h->z+=c->shift[2];else h->x+=c->shift[0];
        int shift=0,height=frame_bound(h,6)-top;
        if(!ladder_test(h,100,top,height,&shift) || !ladder_test(h,-100,top,height,&shift))return 0;
        int center=ladder_test(h,0,top,height,&shift);if(!center)return 0;
        if(center!=1)h->y+=shift;
    }
    if(abs((int16_t)(h->yaw-face))>6370)return 0;
    Sector front=actor_sector(h,h->x+((256*sine(face))>>14),h->y,h->z+((256*sine(face+16384))>>14));
    int ceiling_grab=front.floor!=-32512 && front.floor>h->y && front.ceiling-h->y< -400 && h->y-front.ceiling-819> -72;
    set_anim(h,ceiling_grab?(vertical?233:150):96,-1);
    h->state=h->goal=ceiling_grab?75:10;
    if(vertical && !ceiling_grab)h->frame+=12;
    if(edge>0)h->y+=c->front.floor-frame_bound(h,4);else h->y=ledge-frame_bound(h,4);
    if(edge>0 || vertical){h->x+=c->shift[0];h->z+=c->shift[2];}
    h->ledge=h->y+frame_bound(h,4);h->yaw=face;h->hands_busy=1;
    h->speed=vertical?0:2;h->fall=h->gravity=!vertical;
    if(vertical)h->torso_yaw=h->torso_pitch=0;
    if(ceiling_grab)h->head_yaw=h->head_pitch=h->torso_yaw=h->torso_pitch=0;
    Sector room=actor_sector(h,h->x,h->y-381,h->z);if(room.room>=0)h->room=room.room;
    return 1;
}
static void jump_motion(Tr3Home *h,unsigned keys,int angle,int previous_x,int previous_y,int previous_z){
    int old_x=h->x,old_z=h->z;
    int forward_jump=h->state==3;
    const uint8_t *a=anim(h);
    int acceleration=tr3_i32(a+12);
    int64_t velocity=tr3_i32(a+8)+(int64_t)acceleration*(h->frame-tr3_u16(a+16));
    /* During takeoff the jump collision handler already owns movement.
       The animation's jump command enables gravity a few frames later. */
    if(h->gravity){
        h->speed+=(velocity>>16)-((velocity-acceleration)>>16);
        h->fall+=h->fall<128?6:1;h->y+=h->fall;
    }else h->speed=velocity>>16;
    int x=h->x+((h->speed*sine(angle))>>14),z=h->z+((h->speed*sine(angle+16384))>>14);
    if(h->state==11){
        h->x=x;h->z=z;h->gravity=1;
        HomeContact c={0};c.radius=100;c.positive=32512;c.negative=0;c.ceiling=192;c.facing=(int16_t)h->yaw;
        c.old[0]=previous_x;c.old[1]=previous_y;c.old[2]=previous_z;
        home_contact(h,&c,h->x,h->y,h->z,h->room,762);
        h->motion_angle=c.facing;h->motion_valid=1;
        if(jump_catch(h,&c,keys,0))return;
        /* DeflectEdgeJump 43dfc0 shifts first and preserves frontal reach. */
        h->x+=c.shift[0];h->y+=c.shift[1];h->z+=c.shift[2];
        if(c.type==2)h->yaw=(int16_t)(h->yaw+910);
        else if(c.type==4)h->yaw=(int16_t)(h->yaw-910);
        else if(c.type==8 || c.type==16){if(h->fall<=0)h->fall=1;}
        else if(c.type==32){
            h->x-=(100*sine(c.facing))>>14;h->z-=(100*sine(c.facing+16384))>>14;
            h->speed=0;if(h->fall<=0)h->fall=16;
        }
        home_contact(h,&c,h->x,h->y,h->z,h->room,762);
        h->x+=c.shift[0];h->y+=c.shift[1];h->z+=c.shift[2];
        if(h->fall>0 && c.mid.floor<=0){h->goal=land_damage(h)?8:2;h->y+=c.mid.floor;h->fall=h->gravity=0;}
        h->motion_angle=c.facing;h->motion_valid=1;
        Sector room=actor_sector(h,h->x,h->y-381,h->z);if(room.room>=0)h->room=room.room;
        return;
    }
    if(h->state==3 || h->state==9 || (h->state>=25 && h->state<=27) ||
       h->state==28 || h->state==52 || h->state==53 || h->state==74){
        /* Original 4422d0/442610/442fd0/443040: retain the contact's floor
           through deflection. Re-querying it after a side correction can
           incorrectly turn a wall into a landing surface. */
        int state=h->state;
        int running_jump=state==3 || state==74;
        if(state!=9)angle=(int16_t)(h->yaw+((running_jump && h->speed<0) || state==25?32768:state==26?16384:state==27?-16384:0));
        HomeContact c={0};
        c.radius=100;c.positive=32512;c.negative=-384;c.ceiling=192;
        if(state==74){c.negative=-256;c.flags=1;}
        c.old[0]=previous_x;c.old[1]=previous_y;c.old[2]=previous_z;c.facing=(int16_t)angle;
        h->x=x;h->z=z;
        if(state==9)h->gravity=1;
        if(state==28 && h->speed<0)c.facing=(int16_t)(angle-32768);
        home_contact(h,&c,x,h->y,z,h->room,state==28?870:762);
        if(state==28 && jump_catch(h,&c,keys,1))return;
        h->x+=c.shift[0];h->y+=c.shift[1];h->z+=c.shift[2];
        if(state==28){
            if(c.type==32 || c.type==8 || c.type==16 || (c.flags&64))h->fall=1;
            if(c.type)h->speed=h->speed>0?2:-2;
            else if(h->fall< -70){
                if((keys&TR3_FORWARD) && h->speed<5)h->speed++;
                else if((keys&TR3_BACK) && h->speed> -5)h->speed-=2;
            }
        }else if(c.type==2)h->yaw=(int16_t)(h->yaw+910);
        else if(c.type==4)h->yaw=(int16_t)(h->yaw-910);
        else if(c.type==32){
            h->x-=(100*sine(c.facing))>>14;h->z-=(100*sine(c.facing+16384))>>14;
            h->speed=0;c.mid.floor=0;if(h->fall<=0)h->fall=16;
        }else if(state!=9 && (c.type==1 || c.type==16)){
            if(!(h->can_climb && h->speed==2)){
                if(c.mid.floor>512){set_anim(h,32,-1);h->frame++;h->state=h->goal=9;}
                else if(c.mid.floor<=128){set_anim(h,31,-1);h->state=h->goal=14;}
                h->speed/=4;angle=(int16_t)(angle+32768);if(h->fall<=0)h->fall=1;
            }
        }else if(c.type==8 || (state==9 && c.type==16)){if(h->fall<=0)h->fall=1;}
        if(running_jump && h->speed<0)angle=h->yaw;
        if(c.mid.floor<=0 && (state==9 || h->fall>0)){
            h->goal=running_jump && (keys&TR3_FORWARD) && !(keys&TR3_WALK)?1:2;
            int dead=(state==53?h->fall>133:state==52?0:land_damage(h));
            if(dead)h->goal=8;
            h->y+=c.mid.floor;h->gravity=h->fall=0;
            if(state==9 && !dead){set_anim(h,24,-1);h->state=h->goal=2;}
            if(running_jump){
                h->speed=0;advance(h);h->speed=animation_speed(h);
                h->x+=(h->speed*sine(angle))>>14;h->z+=(h->speed*sine(angle+16384))>>14;
            }
        }
        if(state==74)h->y+=c.mid.floor;
        h->motion_angle=(int16_t)angle;h->motion_valid=1;
        Sector room=actor_sector(h,h->x,h->y-381,h->z);if(room.room>=0)h->room=room.room;
        return;
    }
    if(h->state==3 || h->state==52 || h->state==53)angle=h->yaw;
    Sector mid=actor_sector(h,x,h->y-381,z);
    int height=h->state==28?870:762;
    if(mid.room>=0 && mid.floor>mid.ceiling && h->y-height<mid.ceiling){
        if(mid.monkey && (keys&TR3_ACTION) && (h->state==28 || h->state==11)){
            set_anim(h,h->state==28?233:150,-1);h->state=h->goal=75;
            h->speed=h->gravity=h->fall=0;h->x=x;h->z=z;h->y=mid.ceiling+704;h->room=mid.room;return;
        }
        h->y=mid.ceiling+height;if(h->fall<=0)h->fall=1;
    }
    int facing=(int16_t)((angle+8192)&0xc000);
    int sx=sine(facing)/16384,sz=sine(facing+16384)/16384;
    int fx=x+100*sx,fz=z+100*sz;
    Sector front=actor_sector(h,fx,h->y-381,fz);
    int wall=front.floor<h->y-(h->state==11?0:384) || front.floor==front.ceiling;
    int push_x=0,push_z=0;
    int hit_static=static_contact(h,mid.room,x,z,height,&push_x,&push_z);
    Sector head=actor_sector(h,x,h->y-height,z);
    if(!hit_static && head.room!=mid.room)
        hit_static=static_contact(h,head.room,x,z,height,&push_x,&push_z);
    if(wall || hit_static){
        /* Apply the mesh separation after the sector test. A railing can
           extend farther into the hall than the sector face beneath it. */
        int separated_x=x+push_x,separated_z=z+push_z;
        if(sx && (fx>>10)!=(h->x>>10))x=sx>0?(fx&~1023)-101:(fx|1023)+102;
        if(sz && (fz>>10)!=(h->z>>10))z=sz>0?(fz&~1023)-101:(fz|1023)+102;
        if(push_x && !(wall && sx && h->state==28))x=separated_x;
        if(push_z && !(wall && sz && h->state==28))z=separated_z;
        if(h->state!=28 && h->state!=11 && h->state!=9 && !(h->can_climb && h->speed<=2)){
            if(front.floor==front.ceiling){x=old_x;z=old_z;}
            int clearance=mid.floor-h->y;
            if(clearance>512){set_anim(h,32,-1);h->frame++;h->state=h->goal=9;}
            else if(clearance<=128){
                set_anim(h,31,-1);h->state=h->goal=14;
                if(clearance<=0 && h->fall>0 && !forward_jump && (mid.tilt_x || mid.tilt_z)){
                    h->x=old_x;h->z=old_z;h->y=mid.floor;h->speed/=4;
                    h->gravity=h->fall=0;h->goal=2;return;
                }
            }
            h->speed/=4;h->fall_angle=angle+32768;if(h->fall<=0)h->fall=1;
            h->deflected=h->state==3 || h->state==52 || h->state==53;
        }
    }
    h->x=x;h->z=z;
    mid=actor_sector(h,x,h->y-381,z);
    if(mid.room>=0)h->room=mid.room;
    if(wall && h->can_climb && (keys&TR3_ACTION) && h->state==28 && h->fall>0 && abs((int16_t)(h->yaw-facing))<=6370){
        int hands=h->y+frame_bound(h,4);
        if((hands>>8)!=((hands+h->fall)>>8)){
            h->ledge=(hands+h->fall)&~255;set_anim(h,96,-1);h->frame+=12;h->goal=10;
            h->y=h->ledge-frame_bound(h,4);h->x-=2*sx;h->z-=2*sz;
            h->yaw=facing;h->gravity=h->speed=h->fall=0;return;
        }
    }
    if(wall && !hit_static && (keys&TR3_ACTION) && (h->state==11 || h->state==28) &&
       abs((int16_t)(h->yaw-facing))<=6370 && (h->state==28 || mid.floor-h->y>=200) &&
       h->y-height-mid.ceiling>=384 && front.floor!=-32512 && (h->state==28 || front.floor>front.ceiling)){
        int distance=front.floor-h->y-frame_bound(h,4);
        Sector left=actor_sector(h,fx+100*sz,h->y-381,fz-100*sx);
        Sector right=actor_sector(h,fx-100*sz,h->y-381,fz+100*sx);
        if(((distance>=0 && distance+h->fall<=0) || (distance<=0 && distance+h->fall>=0))
           && abs(left.floor-right.floor)<60){
            int vertical=h->state==28;
            set_anim(h,96,-1);if(vertical)h->frame+=12;
            h->goal=10;h->yaw=facing;h->ledge=front.floor;h->y=h->ledge-frame_bound(h,4);
            h->gravity=!vertical;h->speed=vertical?0:2;h->fall=!vertical;return;
        }
    }
    /* 440af9: a vertical jump touching geometry keeps only two units of
       lateral speed; a static frame contact also prevents air steering. */
    if(h->state==28 && (wall || hit_static))h->speed=h->speed>0?2:-2;
    else if(h->state==28 && h->fall< -70){
        if((keys&TR3_FORWARD) && h->speed<5)h->speed++;
        else if((keys&TR3_BACK) && h->speed> -5)h->speed-=2;
    }
    if(mid.floor>mid.ceiling && h->fall>0 && h->y>=mid.floor){
        if(h->state==11){h->x=old_x;h->z=old_z;}
        int lethal_dive=h->state==53 && h->fall>133;
        h->y=mid.floor;h->gravity=h->fall=0;
        h->goal=forward_jump && (keys&TR3_FORWARD) && !(keys&TR3_WALK)?1:2;
        if(lethal_dive)h->goal=8;
        if(forward_jump){
            advance(h);h->speed=animation_speed(h);
            h->x+=(h->speed*sine(angle))>>14;h->z+=(h->speed*sine(angle+16384))>>14;
        }
        if(h->state==9){set_anim(h,24,-1);h->goal=2;}
    }
}
