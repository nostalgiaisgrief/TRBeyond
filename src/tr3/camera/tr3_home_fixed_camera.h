#ifndef TR3_HOME_FIXED_CAMERA_H
#define TR3_HOME_FIXED_CAMERA_H
static const uint8_t *world_item_frame(const Tr3Level *l,const Tr3HomeItem *p);
/* Home's authored fixed cameras: CalculateCamera 4198fc / FixedCamera 41a000.
   Both target object 304; its static animation bounds supply the aim height.
   FixedCamera calls MoveCamera with speed 1 regardless of trigger speed. */
static int home_fixed_camera(Tr3Home *h){
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled)return 0;
    for(unsigned i=0;i<w->count;i++){
        const Tr3HomeItem *train=w->items+i;if(train->object!=110 || !train->item_flags[3])continue;
        const uint8_t *f=tr3_home_frame(h);h->target[0]=h->x;h->target[1]=h->y+(tr3_i16(f+4)+tr3_i16(f+6))/2;h->target[2]=h->z;
        h->eye[0]=train->health;h->eye[1]=train->floor;h->eye[2]=train->box;h->camera_room=train->other_room;
        tr3_camera_bounce(h->eye,h->target,&w->camera_bounce,&w->control_random);h->look_cached=0;return 1;
    }
    w->fixed_return=w->fixed_was && !w->fixed_active;
    w->fixed_last=w->fixed_index;
    if(!w->fixed_active || (unsigned)w->fixed_index>=h->level->cameras.count){w->fixed_was=0;return 0;}
    if((unsigned)w->fixed_target<w->count){
        const Tr3HomeItem *p=w->items+w->fixed_target;const uint8_t *frame=world_item_frame(h->level,p);
        h->target[0]=p->x;h->target[1]=p->y+(tr3_i16(frame+4)+tr3_i16(frame+6))/2;h->target[2]=p->z;
    }
    const uint8_t *p=h->level->cameras.data+16*w->fixed_index;
    for(int i=0;i<3;i++)h->eye[i]=tr3_i32(p+4*i);
    tr3_camera_bounce(h->eye,h->target,&w->camera_bounce,&w->control_random);
    HomeCameraPoint eye={h->eye[0],h->eye[1],h->eye[2],tr3_i16(p+12)};
    Sector s=camera_sector(h,eye);h->camera_room=s.room>=0?s.room:eye.room;
    if(w->fixed_timer && !--w->fixed_timer)w->fixed_timer=-1;
    w->fixed_was=1;h->look_cached=0;return 1;
}
#endif
