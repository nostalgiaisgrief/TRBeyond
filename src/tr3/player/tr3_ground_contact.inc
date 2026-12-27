/* The grid shift leaves one unit between the collision radius and a solid
   sector. Walking and running stop on different animation frames (441f90,
   442140), according to which foot was on the ground at impact. */
static void solid_wall(Tr3Home *h,int x,int z,int front_x,int front_z){
    if((front_x>>10)!=(h->x>>10))h->x=front_x>h->x?(front_x&~1023)-101:(front_x|1023)+102;
    else h->x=x;
    if((front_z>>10)!=(h->z>>10))h->z=front_z>h->z?(front_z&~1023)-101:(front_z|1023)+102;
    else h->z=z;
    int stop=11,state=2;
    if(h->state==0 && h->frame>=22 && h->frame<=57)stop=h->frame>=29 && h->frame<=47?3:2;
    if(h->state==1 && h->animation==0){stop=h->frame<=9?53:54;state=12;h->roll=0;}
    set_anim(h,stop,-1);h->state=state;h->goal=2;h->speed=0;
}
/* 429e50 interpolates Lara's collision bounds between the level keyframes. */
static int frame_bound(const Tr3Home *h,int offset){
    const uint8_t *f=tr3_home_frame(h),*a=anim(h);
    if(!f)return 0;
    int v=tr3_i16(f+offset),rate=a[4],fraction=(h->frame-tr3_u16(a+16))%rate;
    if(!fraction)return v;
    int remaining=tr3_u16(a+18)-(h->frame-tr3_u16(a+16))+fraction;
    if(remaining<rate)rate=remaining;
    const uint8_t *next=f+2*a[5];
    if(rate && next+18<=h->level->frames.data+h->level->frames.count*2)
        v+=(tr3_i16(next+offset)-v)*fraction/rate;
    return v;
}
int tr3_home_frame_bound(const Tr3Home *h,int offset){return frame_bound(h,offset);}
static int animation_speed(const Tr3Home *h){
    const uint8_t *a=anim(h);
    return (tr3_i32(a+8)+(int64_t)tr3_i32(a+12)*(h->frame-tr3_u16(a+16)))>>16;
}
/* 43d980 handles two- and three-click vaults when walking or running into a
   face with Action held. Both hands must fit on the same clear ledge. */
static int ladder_stance_radius(Tr3Home *h,int radius);
static int ground_vault_contact(Tr3Home *h,int x,int z,const HomeContact *previous){
    if(h->hands_busy)return 0;
    int facing=(int16_t)((h->yaw+8192)&0xc000);
    if(abs((int16_t)(h->yaw-facing))>0x1554)return 0;
    HomeContact c={0};c.radius=100;c.positive=32512;c.negative=-384;c.flags=1;c.facing=(int16_t)h->yaw;
    /* Wading stop control 440817 temporarily widens the vault query to 102.
       At a bath rim, the normal 100-unit body query can miss this contact. */
    if(!previous && h->water==4 && h->state==2)c.radius=102;
    c.old[0]=h->x;c.old[1]=h->y;c.old[2]=h->z;
    home_contact(h,&c,x,h->y,z,h->room,762);
    if(previous)c=*previous;
    int rise=-c.front.floor;
    if(c.type!=1)return 0;
    if(rise<384 || rise>1920 || abs(c.left2.floor-c.right2.floor)>=60){
        /* TR3 PC 43dc6c: stopped waders can mount a ladder after the
           vault checks. Use the widened contact for both hand probes. */
        if(previous || h->water!=4 || h->state!=2 || !h->can_climb ||
           (rise<=1024 && c.front.ceiling<506) || c.mid.ceiling> -518)return 0;
        h->x+=c.shift[0];h->z+=c.shift[2];
        if(!ladder_stance_radius(h,c.radius))return 0;
        set_anim(h,11,-1);h->goal=56;advance(h);
        h->yaw=facing;h->hands_busy=1;
        return 1;
    }
    if(rise<=896 && (c.front.floor<c.front.ceiling || c.left2.floor<c.left2.ceiling || c.right2.floor<c.right2.ceiling))return 0;
    h->x=x+c.shift[0];h->z=z+c.shift[2];
    h->yaw=facing;
    if(rise>896){
        set_anim(h,11,-1);h->goal=28;h->jump_velocity=-3-(int)sqrt(12*rise-9600);
        advance(h);return 1;
    }
    h->y+=c.front.floor+(rise<=640?512:768);
    set_anim(h,rise<=640?50:42,-1);h->state=19;h->goal=2;h->hands_busy=1;
    return 1;
}
static int ground_vault(Tr3Home *h,int x,int z){return ground_vault_contact(h,x,z,NULL);}
