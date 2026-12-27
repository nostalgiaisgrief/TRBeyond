static int home_install(Tr3Level *next,Tr3Home initial){
    /* The loading picture outlives the title level and its audio/resources.
       Keep this texture until the post-load fade has finished. */
    GLuint picture=loading_picture;loading_picture=0;
    tr3_title_end();loading_picture=picture;
    home=initial;level=next;visual_water_profile=tr3_water_profile(campaign_levels[start_level].file);init_geometry();init_meshes();
    hybrid_water_load(campaign_levels[start_level].file);
    tr3_home_set_sound_sink(&home,home_sound_event,NULL);
    home.bubble_sink=home_bubble_event;
    home.water_sink=home_water_event;home.before_camera=home_before_camera;
    home.frame_sink=home_frame_event;
    home.light_sink=home_light_event;
    home.spark_sink=home_spark_event;
    font_base=-1;
    for(unsigned i=0;i<level->sequences.count;i++){
        const uint8_t *p=level->sequences.data+8*i;
        if(tr3_u32(p)==356)font_base=tr3_i16(p+6);
    }
    if(!load_movement_effects())return 0;
    memset(inventory_cursor,0,sizeof inventory_cursor);inventory_captured=0;
    home_test_half_tick=0;tr3_home_clock_reset();home_phase=HOME_PLAY;inventory_motion=inventory_use=menu_return_age=0;home_death_ticks=home_death_requested=0;home_death_buttons=0;
    visual_tick=0;memset(visual_cache,0,sizeof visual_cache);memset(visual_cache_tick,255,sizeof visual_cache_tick);
    memset(&home_hair,0,sizeof home_hair);if(!save_installing)home_hair_update();
    home_health_time=40;home_last_health=home.health;
    if(start_level==0 && !save_installing)home_records_load();
    home_effects_restoring=save_installing;home_effects_init();home_effects_restoring=0;
    if(play_audio && tr3_home_music(&home,0)){play_wad((unsigned)tr3_home_music(&home,0));music_loop=1;}
    return 1;
}
#include "tr3_jungle_ending.h"
#include "../ui/tr3_save_menu.h"
int tr3_home_failed(void){return home_phase==HOME_FAILED;}
static int home_simulation_active(void){
 return !save_screen && !c_paused && !sound_screen && !c_screen && !detail_screen && (home_phase==HOME_PLAY || home_phase==HOME_LOAD_FADE_OUT);
}
/* Evaluate the room draw pass once per simulation tick, not per interpolated frame. */
static void home_corpse_blood_tick(void){
 /* Static routes have level item records but no live corpse state. */
 if(!tr3_home_item(&home,0))return;
 int pending=0;for(unsigned i=0;i<tr3_home_item_count(&home);i++){int age=tr3_home_item(&home,i)->after_death;if(age>0 && age<32){pending=1;break;}}if(!pending)return;
 double dx=home.target[0]-home.eye[0],dy=home.target[1]-home.eye[1],dz=home.target[2]-home.eye[2];
 double yaw=atan2(dx,dz),pitch=atan2(dy,hypot(dx,dz)),sy=sin(yaw),cy=cos(yaw),sp=sin(pitch),cp=cos(pitch);
 double m[16]={cy,sp*sy,-cp*sy,0,0,-cp,-sp,0,-sy,sp*cy,-cp*cy,0,0,0,0,1};
 double eye[3]={home.eye[0],home.eye[1],home.eye[2]};for(int row=0;row<3;row++)m[12+row]=-(m[row]*eye[0]+m[4+row]*eye[1]+m[8+row]*eye[2]);
 int width=visual_width?visual_width:640,height=visual_height?visual_height:480;double pixel=visual_pixel_scale?visual_pixel_scale:1;
 for(int col=0;col<4;col++)m[col*4]*=pixel;
 TombScreenRect rooms[1024];tr3_room_visibility(level,home.camera_room,eye,m,width,height,height/(2*tan(80*PI/360)*.75),rooms);
 for(unsigned room=0;room<level->room_count && room<1024;room++)if(rooms[room].right>rooms[room].left && rooms[room].top>rooms[room].bottom){
  for(unsigned before=UINT32_MAX;;){int next=-1;unsigned order=0;
   for(unsigned i=0;i<tr3_home_item_count(&home);i++){const Tr3HomeItem *p=tr3_home_item(&home,i);if(p->after_death>0 && p->after_death<32 && p->room==(int)room && p->room_order<before && (next<0 || p->room_order>order)){next=(int)i;order=p->room_order;}}
   if(next<0)break;before=order;tr3_home_corpse_blood(&home,(unsigned)next);
  }
 }
}
static void home_simulation_tick(unsigned keys){
        unsigned death_input=keys|home_death_buttons;home_death_buttons=0;
        if(home.health<=0 && (home_death_requested || tr3_death_ready(home_death_ticks,death_input))){
            if(start_level==0){int audio=play_audio;tr3_title_end();if(!tr3_title_begin(audio))home_phase=HOME_FAILED;return;}
            if(home_death_requested){inventory_enter();home_phase=HOME_PASSPORT;passport_page=option_index=0;passport_pose=0;inventory_motion=inventory_use=menu_return_age=0;inventory_age=0;inventory_selected=1;inventory_select_age=inventory_turn=0;memset(inventory_spin,0,sizeof inventory_spin);c_block_all();return;}
            /* Original first arms inventory mode 2, then opens it next tick. */
            home_death_requested=1;
        }
        if(!home_render_tick)home_render_capture();
        int previous_health=home.health;tr3_home_set_perspective(&home,(int)((visual_height?visual_height:480)/(2*tan(80*PI/360)*.75)));tr3_home_step(&home,keys);
        if(c_pad && c_vibration && home.health<previous_health)SDL_RumbleGamepad(c_pad,18000,28000,120);visual_tick++;home_effects_tick();home_corpse_blood_tick();home_hud_tick();home_audio_step();home_render_capture();
        if(tr3_home_completed(&home)){home_finish();return;}
        if(tr3_home_inventory_requested(&home)){
            if(home_phase==HOME_LOAD_FADE_OUT)tr3_home_inventory_cancel(&home);
            else{int entries[32];if(home_inventory_list(1,entries))home_inventory_open(HOME_KEYS);else tr3_home_inventory_cancel(&home);}
        }
}
void tr3_home_clock_reset(void){home_simulation_accumulator=0;home_simulation_actions=0;home_render_reset();}
/* Independent 30 Hz simulation, supplied wall time by the host. Rendering
   never advances this clock. One-shot input survives frames without a tick. */
void tr3_home_update(double seconds,unsigned keys){
 sound_held=((keys&TR3_LEFT)?4:0)|((keys&TR3_RIGHT)?8:0);
 if(!home_simulation_active()){tr3_home_clock_reset();return;}
 home_render_enabled=1;
 home_simulation_actions|=keys&(32u|TR3_FLARE);
 home_simulation_accumulator+=fmax(0,fmin(.25,seconds));
 while(home_simulation_accumulator+1e-12>=1./30){
  home_simulation_accumulator=fmax(0,home_simulation_accumulator-1./30);
  unsigned input=(keys&~(32u|TR3_FLARE))|home_simulation_actions;home_simulation_actions=0;
  home_simulation_tick(input);
  if(!home_simulation_active()){tr3_home_clock_reset();break;}
 }
}
