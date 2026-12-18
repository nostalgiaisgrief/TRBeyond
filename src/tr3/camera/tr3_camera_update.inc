#include "tr3_home_camera.h"
#include "tr3_home_look.h"
#include "tr3_home_fixed_camera.h"
static void camera(Tr3Home *h,int reset){
    if(!h->camera_control_valid)camera_control(h);
    if(reset){int initial[]={0,-1820,1536,10,0};memcpy(h->camera_control,initial,sizeof initial);}
    HomeWorld *w=h->level->home_world;
    if(w && w->enabled && w->camera_defer && !reset)return;
    /* ControlPhase 4203b8: hair precedes CalculateCamera. */
    if(!reset && h->before_camera)h->before_camera(h->sound_user);
    /* CalculateCamera 419961: non-positional underwater loop, old camera room. */
    if(!reset && h->sound_sink && (unsigned)h->camera_room<h->level->room_count && (h->level->rooms[h->camera_room].flags&1)){
        Tr3HomeSound event={60,-1,0,0,0,2};h->sound_sink(h->sound_user,&event,tr3_home_sound_random(h));
    }
    if(!reset && home_fixed_camera(h))return;
    int fixed_return=w && w->enabled && w->fixed_return;
    if(fixed_return)h->camera_key[0]=INT_MIN;
    const uint8_t *f=tr3_home_frame(h);
    int top=f?tr3_i16(f+4):-775,bottom=f?tr3_i16(f+6):0;
    int near=f?tr3_i16(f+8):0,far=f?tr3_i16(f+10):0;
    const uint8_t *a=anim(h);
    int rate=a[4],elapsed=h->frame-tr3_u16(a+16),fraction=rate?elapsed%rate:0;
    if(f && fraction){
        const uint8_t *next=f+a[5]*2;
        int remaining=tr3_u16(a+18)-elapsed+fraction;
        if(remaining<rate)rate=remaining;
        if(rate>0 && next+18<=h->level->frames.data+h->level->frames.count*2){
            top+=(tr3_i16(next+4)-top)*fraction/rate;
            bottom+=(tr3_i16(next+6)-bottom)*fraction/rate;
            near+=(tr3_i16(next+8)-near)*fraction/rate;
            far+=(tr3_i16(next+10)-far)*fraction/rate;
        }
    }
    int target[]={h->x,h->y+bottom+((3*(top-bottom))>>2),h->z};
    if(h->looking){h->target[1]+=(target[1]-256-h->target[1])>>2;camera_look(h);h->camera_last_look=1;return;}
    h->look_cached=0;
    if(w && w->enabled && (w->pistols.status==2 || w->pistols.status==4))target[1]-=256;
    if(h->camera_control[4]==1 && f){
        int center=(near+far)/2;
        target[0]+=(center*sine(h->yaw))>>14;target[2]+=(center*sine(h->yaw+16384))>>14;
    }
    for(int i=0;i<3;i++)h->target[i]=(reset || fixed_return || h->camera_last_look)?target[i]:h->target[i]+((target[i]-h->target[i])>>2);
    if(h->camera_last_look)h->camera_key[0]=INT_MIN;
    camera_chase(h,reset);
    h->camera_last_look=0;
    if(w)w->fixed_return=0;
}
