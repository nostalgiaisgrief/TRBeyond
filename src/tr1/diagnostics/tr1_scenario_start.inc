static void pool_start(void) {
    tomb_objects_reset(&objects);
    audio_stop();tomb_sound_output_reset(sound_output);camera.ready=0;render_reset();paused=0;camera_hold=0;
    tomb_playtest_init(&play,level,sine_table,visual);
    play.lara.actor.x=40448; play.lara.actor.y=3328; play.lara.actor.z=57800;
    play.lara.actor.room=13; play.lara.actor.yaw=0;
    play.animation.move_angle=0;
}
/* Reproducible Caves slope fixture, also used by the native integration test. */
static void slope_start(int backward) {
    tomb_objects_reset(&objects);
    audio_stop();tomb_sound_output_reset(sound_output);camera.ready=0;render_reset();paused=0;camera_hold=0;
    orbit=0;distance=1536;elapsed=0;accumulator=0;pose_mode=0;
    tomb_playtest_init(&play,level,sine_table,visual);play.movement_only=1;play.objects=&objects;
    TombActor *a=&play.lara.actor;
    a->x=73216;a->y=1024;a->z=14848;a->room=0;a->yaw=backward?-16384:16384;
    play.animation.move_angle=a->yaw;
}
static void switch_start(int which) {
    static const unsigned switches[3]={10,42,52};
    tomb_objects_reset(&objects);
    audio_stop();tomb_sound_output_reset(sound_output);camera.ready=0;render_reset();paused=0;camera_hold=0;
    orbit=0;distance=1536;elapsed=0;accumulator=0;pose_mode=0;
    tomb_playtest_init(&play,level,sine_table,visual);play.movement_only=1;play.objects=&objects;
    const TombActor *s=&objects.items[switches[which]].actor;TombActor *a=&play.lara.actor;
    a->x=s->x+(s->yaw==16384?400:s->yaw==-16384?-400:0);
    a->z=s->z+(s->yaw==0?400:s->yaw==-32768?-400:0);
    a->y=s->y;a->room=s->room;a->yaw=s->yaw;play.animation.move_angle=a->yaw;
}
static void hazard_start(int which) {
    tomb_objects_reset(&objects);audio_stop();tomb_sound_output_reset(sound_output);
    camera.ready=0;render_reset();paused=0;camera_hold=0;orbit=0;distance=1536;elapsed=0;accumulator=0;pose_mode=0;
    tomb_playtest_init(&play,level,sine_table,visual);play.movement_only=1;play.objects=&objects;
    TombActor *a=&play.lara.actor;
    if(which==0){a->x=25088;a->y=4607;a->z=54784;a->room=14;a->yaw=-32768;}
    else if(which==1){a->x=36352;a->y=2048;a->z=74240;a->room=32;a->yaw=0;}
    else {a->x=74752;a->y=3072;a->z=22016;a->room=6;a->yaw=0;}
    play.animation.move_angle=a->yaw;
}
static void combat_start(int species) {
    audio_stop();tomb_sound_output_reset(sound_output);camera.ready=0;render_reset();paused=0;camera_hold=0;
    orbit=0;distance=1536;elapsed=0;accumulator=0;pose_mode=0;draw_requested=0;
    if(tomb_combat_fixture(&play,&objects,sine_table,species)<0)play.status="Combat fixture unavailable";
}
static void pickup_start(int large) {
    audio_stop();tomb_sound_output_reset(sound_output);camera.ready=0;render_reset();paused=0;camera_hold=0;
    orbit=0;distance=1536;elapsed=0;accumulator=0;pose_mode=0;draw_requested=0;inventory_open=0;
    if(tomb_pickup_fixture(&play,&objects,sine_table,large)<0)play.status="Pickup fixture unavailable";
}
static void city_start(int which) {
    audio_stop();tomb_sound_output_reset(sound_output);camera.ready=0;render_reset();paused=0;camera_hold=0;
    orbit=0;distance=1536;elapsed=0;accumulator=0;pose_mode=0;draw_requested=0;inventory_open=0;
    if(!tomb_city_fixture(&play,&objects,sine_table,which))play.status="City fixture unavailable";
}
static void interest_start(void){
    tomb_objects_reset(&objects);audio_stop();tomb_sound_output_reset(sound_output);camera.ready=0;render_reset();paused=0;camera_hold=0;accumulator=0;inventory_open=0;draw_requested=0;
    tomb_playtest_init(&play,level,sine_table,visual);play.objects=&objects;play.movement_only=1;
    play.lara.actor.x=78336;play.lara.actor.y=3072;play.lara.actor.z=32256;play.lara.actor.room=4;play.lara.actor.yaw=0;
}
static void finish_start(void) {
    tomb_objects_reset(&objects);audio_stop();tomb_sound_output_reset(sound_output);camera.ready=0;render_reset();paused=0;camera_hold=0;orbit=0;distance=1536;elapsed=0;accumulator=0;pose_mode=0;inventory_open=0;
    tomb_playtest_init(&play,level,sine_table,visual);play.movement_only=1;play.objects=&objects;
    if(level_number==2){play.lara.actor.x=9728;play.lara.actor.y=-1024;play.lara.actor.z=29184;play.lara.actor.room=87;}
    else if(level_number==3){const TombRoom *r=level->rooms+50;play.lara.actor.x=r->x+3*1024+512;play.lara.actor.z=r->z+512;play.lara.actor.room=50;TombSectorRef ref;TombHeights h;for(int j=0;j<r->nx*r->nz;j++){int x=r->x+j/r->nz*1024+512,z=r->z+j%r->nz*1024+512;if(tomb_find_sector(level,x,r->bottom,z,50,&ref) && tomb_static_heights(level,ref,x,z,0,&h) && (h.trigger_index==4238 || h.trigger_index==4241)){play.lara.actor.x=x;play.lara.actor.y=h.floor;play.lara.actor.z=z;break;}}}
    else {play.lara.actor.x=42496;play.lara.actor.y=7168;play.lara.actor.z=83456;play.lara.actor.room=11;}
}
