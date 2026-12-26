#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "../../platform/windows/raw_mouse.h"
#include <mmsystem.h>
#include <GL/gl.h>
#include "../../shared/render/shooter_crosshair.h"
#include <math.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../app/host.h"
#include "../data/visual.h"
#include "../../shared/render/render_distance.h"
#include "../media/picture.h"
#include "../render/lighting.h"
#include "../world/object_contact.h"
#include "lara_start.h"
#include "../math/fixed.h"
#include "../camera/preview_camera.h"
#include "../camera/follow_camera.h"
#include "../world/hazards.h"
#include "../ai/enemies.h"
#include "../combat/combat.h"
#include "progression.h"
#include "../encounters/peru.h"
#include "../encounters/folly.h"
#include "../ui/text.h"
#include "../inventory/ring.h"
#include "../render/room_visibility.h"
#include "../render/preview_pose.h"
#include "../../shared/render/render_interpolation.h"
#include "tr1_gameplay.h"
#include "../audio/sound_win.h"
#include "../ui/level_select.h"
#include "../encounters/city.h"
#include "../save/save.h"
#include "../coop/coop_lan.h"
#include "../coop/coop_caves.h"
#include "../media/cinematic.h"
#include "../../shared/media/movie.h"

/* Modern presentation of reconstructed DOS simulation and lighting. */
static TombVisual *visual;
static TombLevel *level;
static TombLaraStart start;
static GLuint *tiles;
static TombPlaytest play,partner;
static CavesCoop coop;
static unsigned coop_pack_request;
static int coop_mode,coop_connected,laura_mesh=-1;
static uint32_t coop_signature,coop_camera_random=1;
/* Borrow the preceding level resources only while its cinematic is playing. */
static TombVisual *cinematic_equipment;
static GLuint *cinematic_equipment_tiles;
static int cinematic_sidearm,cinematic_shotgun;

static int settings_draw_distance=DRAW_SMOOTH_FOG;
static int extended_fog_enabled(void){
    return settings_draw_distance==DRAW_MAX_FOG || settings_draw_distance==DRAW_SMOOTH_FOG;
}
static int max_distance_fog_shade(int shade,int depth){
    return tomb_render_fog_shade(shade,depth);
}
static double world_far_distance=20480;
static double world_far_plane(void){
 if(settings_draw_distance==0)return 20480;
 double lo[3]={INFINITY,INFINITY,INFINITY},hi[3]={-INFINITY,-INFINITY,-INFINITY};
 for(size_t j=0;j<level->room_count;j++){
  const TombRoom *r=level->rooms+j;
  double a[3]={r->x,r->top,r->z},b[3]={(double)r->x+r->nx*1024,r->bottom,(double)r->z+r->nz*1024};
  for(int k=0;k<3;k++){lo[k]=fmin(lo[k],a[k]);hi[k]=fmax(hi[k],b[k]);}
 }
 return tomb_render_max_distance(lo,hi);
}
static TombObjects objects;
static int16_t sine_table[1025];
static TombWaterEffect water_effect;
static uint32_t effect_ticks;
static int water_eye,water_room,water_object;
static size_t water_draw_room=SIZE_MAX;
static int room_translucent_pass;
static double effect_focal;
static double render_pixel_scale=1.0;
static int overlay_pass; /* 0: complete overlay, 1: scenery/ring, 2: sharp UI. */
static int pose_mode=0,caves=0;
static int cinema_mode,cinema_fov,cinema_roll,media_busy,media_skip,cutscene_seen,media_test,cutscene_only;
static const char *movie_only;
static int play_movie(const char *,int);
static int play_ending(int);
static int play_cutscene(int);
static int play_cutscene_sequence(int,int);
static double accumulator=0,camera_alpha=1;
static int running=1, paused=0, animation=11, width=960, height=720;
static int return_to_game_selection;
static double orbit=0, distance=1536, elapsed=0, camera_hold=0;
static TombFollowCamera camera;
static int camera_bounce;
static double shooter_previous[3],shooter_current[3];
/* Render-only weapon presentation; reset alongside the camera on load. */
static struct { int weapon; double lower,previous_lower,focus,previous_focus; } fps_view;
static double fps_view_sample(double previous,double current){
    double t=previous+camera_alpha*(current-previous);
    return t*t*(3-2*t);
}
static void fps_view_tick(void){
    if(!camera.ready || !fps_view.weapon || play.shooter.mode!=TOMB_MODE_FPS){
        fps_view.weapon=play.weapon_type;fps_view.lower=fps_view.previous_lower=0;
        fps_view.focus=fps_view.previous_focus=play.shooter.mode_held?1:0;
        return;
    }
    fps_view.previous_lower=fps_view.lower;fps_view.previous_focus=fps_view.focus;
    if(fps_view.weapon!=play.weapon_type){
        if(fps_view.lower<1){fps_view.lower+=.25;if(fps_view.lower>1)fps_view.lower=1;}
        else fps_view.weapon=play.weapon_type;
    }else if(fps_view.lower>0){fps_view.lower-=.25;if(fps_view.lower<0)fps_view.lower=0;}
    fps_view.focus+=play.shooter.mode_held?.25:-.25;
    if(fps_view.focus<0)fps_view.focus=0;if(fps_view.focus>1)fps_view.focus=1;
}
static double block_view_previous,block_view_current;
static double block_view_sample(void){
    return block_view_previous+camera_alpha*(block_view_current-block_view_previous);
}
static TombScreenRect *room_rects;
static int manual_camera=0;
static int playing_track=0,audio_paused=0;
static char audio_error[128];
static TombSoundBank sound_bank;
static TombSoundMixer sound_mixer,ring_sound_mixer;
static TombSoundOutput *sound_output,*ring_sound_output;
static int sound_failed;
static int draw_requested;
static unsigned char menu_blocked_keys[256],held_keys[256],stats_consumed_keys[256];
static void render_reset(void);
static int inventory_key_only,inventory_ring_current[3];
static int inventory_open,inventory_selected,inventory_stats,inventory_keys,level_number=1;
static double level_name_time=5.0;
static double detail_notice_time;
static char detail_notice[128];
static int inventory_capture,transition_test,peru_test,folly_test,midas_test;
static TombRing inventory_ring,ring_previous;
static int ring_interpolate;
static double ring_alpha=1;
static int16_t compass_previous;
static double inventory_accumulator;
static unsigned inventory_input;
static int ring_capture=-1,ring_object=99;
static int16_t compass_angle,compass_velocity;
static GLuint *font_tiles;
static TombInventory level_inventory;
static int load_next_level(void);
static int title_mode,options_ring,death_menu,slot_menu,slot_current,menu_action,option_row;
static int new_game_menu,new_game_level=1;
static int new_game_row,new_game_preference,new_game_mode,controls_page;
static int launch_vr;
static int new_game_custom_id;
enum { COOP_ADDRESS_PAGE=9,COOP_WAIT_PAGE };
static int menu_role,menu_session,setup_stage,address_selected;
static uint32_t session_offer[3],peer_offer[3],build_signature;
static char host_address[16]="127.0.0.1";
#define COOP_VISUAL_OPTIONS (TOMB_3D_PICKUPS|TOMB_SHOW_LEVEL_NAME)
static void menu_coop_wait(void);
static int menu_coop_poll(HWND);
static void menu_coop_leave(HWND window,const char *reason);
#define SHOOTER_BINDINGS_DEFAULT {'W','S','A','D',VK_SHIFT,VK_SPACE,VK_LBUTTON,VK_RBUTTON,'E'}
static const unsigned default_shooter_bindings[]=SHOOTER_BINDINGS_DEFAULT;
static unsigned shooter_bindings[9]=SHOOTER_BINDINGS_DEFAULT;
#define FPS_BINDINGS_DEFAULT {'W','S','A','D',VK_SHIFT,VK_SPACE,'E',VK_LBUTTON,VK_RBUTTON,VK_TAB}
static const unsigned default_fps_bindings[]=FPS_BINDINGS_DEFAULT;
static unsigned fps_bindings[10]=FPS_BINDINGS_DEFAULT;
static const char *fps_binding_names[10]={"Forward","Back","Left","Right","Walk","Jump","Action","Shoot","Weapon Mode","Inventory"};
static unsigned *active_mode_bindings(void){return play.shooter.mode==TOMB_MODE_FPS?fps_bindings:shooter_bindings;}
static const char *shooter_binding_names[9]={"Forward","Back","Left","Right","Walk","Jump","Action","Draw Weapon","Inventory"};
static uint32_t new_game_options;
static int home_from_level_select;
static int save_levels[17],settings_music=10,settings_sound=10,settings_detail=2,settings_vr_deadzone=18;
static int settings_framerate=0,settings_vsync=1,settings_force43=0;
/* Visual styles are independent of source IDs; Custom is a preset status. */
static const char *visual_style_names[]={"PS1","DOS","DOS 3DFX","PS1 Colour with DOS Effect"};
static const char *preset_names[]={"Optimal","DOS","DOS 3DFX","PS1"};
static int settings_water_style=3,settings_ps1_extra_effects=1,settings_preset=0,settings_source_preset=0;
static const char *source_preset_names[]={"Optimal","DOS","PS1"};
static int settings_full_colour=1,settings_texture_filtering=0;
static int water_ps1_colour(void){return settings_water_style==0 || settings_water_style==3;}
static int water_tint(int wet){return water_ps1_colour()?(water_eye || wet?2:0):settings_water_style==2?(water_eye || wet?1:0):water_eye;}
static int front_capture,front_test,autosave_switch_test;
static int door_render_test,block_render_test,remaining_render_test,jaw_render_test,jaw_diagnostic;
static FILE *jaw_log;
static int lighting_test,interpolation_test,water_render_test;
static char menu_error[128];
static TombLevel *title_level;
static TombVisual *title_visual;
static GLuint *title_tiles,*title_font_tiles,title_backdrop;
/* DOS default layout at 0xc20fc; native binding order puts Roll before Look. */
#define BINDINGS_DEFAULT {VK_UP,VK_DOWN,VK_LEFT,VK_RIGHT,VK_DELETE,VK_NEXT,VK_SHIFT,VK_MENU,VK_CONTROL,VK_SPACE,VK_END,VK_NUMPAD0,VK_ESCAPE}
static const unsigned default_bindings[]=BINDINGS_DEFAULT;
static unsigned bindings[13]=BINDINGS_DEFAULT;
static const char *binding_names[13]={"Run","Back","Left","Right","Step Left","Step Right","Walk","Jump","Action","Draw Weapon","Roll","Look","Inventory"};
static int binding_wait;
static void mouse_release(void);
static void mouse_inventory_begin(void);
static void inventory_begin(void);
static int crystal_pending=-1,crystal_held,level_start_save;
static int passport_shortcut,passport_save;
static void refresh_slots(void);
static int backdrop_dirty,backdrop_shade,pause_resuming;
static double pause_darkness;
static void toggle_game_pause(void){
    if(paused){pause_resuming=!pause_resuming;return;}
    paused=1;pause_resuming=0;pause_darkness=0;backdrop_dirty=1;
}
static void advance_pause_fade(double dt){
    /* The inventory ring changes its shade by one unit per 30 Hz tick. */
    if(pause_resuming)pause_darkness=fmax(0,pause_darkness-30*dt);
    else pause_darkness=fmin(16,pause_darkness+30*dt);
}
static void finish_pause_frame(void){
    if(paused && pause_resuming && pause_darkness==0){paused=0;pause_resuming=0;}
}
static unsigned char *cinematic_pixels,cinematic_palette[768],cinematic_light[256];
static int cinematic_width,cinematic_height;
static void frontend_title(void);
static void ui_text(int,int,const char *,unsigned);
static double ui_scale(void);
static int load_game_level(int,int,const char *);
#include "../data/preview_sources.h"
static void asset_path(char *path,const char *file){
 char relative[100];snprintf(relative,sizeof relative,"DATA/%s",file);
 size_t n=strlen(relative);if(!(source_legacy && source_selected==1) && n>4 && !_stricmp(relative+n-4,".PHD"))memcpy(relative+n-4,".TBL",5);
 if(source_selected==0 && n>4 && !_stricmp(relative+n-4,".PCX"))memcpy(relative+n-4,".tbi",5);
 source_path(path,relative);
}
static void game_level_path(char *path,int number){
 if(custom_campaign_id){custom_path(path,custom_campaign_id,"Game/level.phd");return;}
 if(number>=UB_FIRST_LEVEL){char relative[80];snprintf(relative,sizeof relative,"DATA/%s",level_choices[number].file);ub_path(path,relative);}
 else asset_path(path,level_choices[number].file);
}
#include "../save/tr1_save_session.inc"
static void settings_path(char *path){snprintf(path,MAX_PATH,"%s/Config/TR1/settings.ini",install_root);}
static unsigned *control_bindings(void){return controls_page==2?fps_bindings:controls_page?shooter_bindings:bindings;}
#include "../input/preview_gamepad.h"
#include "../settings/preview_settings.h"

#include "../audio/tr1_audio_session.inc"
#include "../camera/tr1_camera_update.inc"
#include "../diagnostics/tr1_scenario_start.inc"
static unsigned u16(const unsigned char *p) { return p[0]|((unsigned)p[1]<<8); }
static int s16(const unsigned char *p) { return tomb_word(u16(p)); }
static int32_t s32(const unsigned char *p) {
    return tomb_long((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));
}
static void colour(unsigned index,float shade) {
    const unsigned char *p=visual->palette+3*(index&255);
    glColor3f(p[0]/63.f*shade,p[1]/63.f*shade,p[2]/63.f*shade);
}
static void audio_route(const wchar_t *endpoint){
    /* Keep mixer positions/voices but replace WinMM handles bound to the old
       endpoint. This includes menu effects and the already-playing CD track. */
    int music=music_output!=NULL,world=sound_output!=NULL,ring=ring_sound_output!=NULL,speech=speech_effect_output!=NULL;
    tomb_sound_output_close(music_output);tomb_sound_output_close(sound_output);tomb_sound_output_close(ring_sound_output);
    tomb_sound_output_close(speech_effect_output);
    if(!tomb_sound_output_route(endpoint))fprintf(stderr,"VR audio endpoint unavailable; using Windows default output\n");
    music_output=music?music_stream_open(&music_mixer,32767):NULL;
    sound_output=world?tomb_sound_output_open(&sound_mixer):NULL;
    ring_sound_output=ring?tomb_sound_output_open(&ring_sound_mixer):NULL;
    speech_effect_output=speech?tomb_sound_output_open(&speech_effect_mixer):NULL;
    tomb_sound_output_volume(music_output,settings_music);tomb_sound_output_volume(speech_effect_output,settings_sound);
    tomb_sound_output_volume(sound_output,settings_sound);tomb_sound_output_volume(ring_sound_output,settings_sound);
}
#include "../vr/preview_xr.h"
static int autosave_switch_held(size_t index){return play.shooter.mode==TOMB_MODE_VR && (vr.hands[0].lever==(int)index || vr.hands[1].lever==(int)index);}
static int vr_hand_ring(void){return inventory_open && vr.menu_open && !title_mode && !death_menu && !objects.progress->complete;}
static int inventory_pauses(void){return inventory_open && !coop_connected && (crystal_pending>=0 || level_start_save || !vr_hand_ring());}
#include "../render/preview_lighting.h"
#include "../render/preview_interpolation.h"
#include "../render/tr1_mesh_draw.inc"
#include "../render/tr1_actor_draw.inc"
#include "../render/tr1_lightning_draw.h"
#include "../render/tr1_object_draw.inc"
#include "../render/preview_water.h"
#include "../render/preview_shadow.h"
#ifdef TOMB_BUILD_TESTS
#include "../../../tests/lighting_render.h"
#endif

#include "../render/tr1_texture_upload.inc"
#include "tr1_level_flow.inc"
static void inventory_sound(void) {
    if(!inventory_ring.sound)return;
    const double origin[3]={0,0,0};
    TombSoundEvent event={5,inventory_ring.sound,2,0,0,0,NULL};
    tomb_sound_output_event(ring_sound_output,&event,0,origin);
}
static void inventory_begin(void) {
    crystal_pending=-1;level_start_save=0;
    vr.menu_open=play.shooter.mode==TOMB_MODE_VR && !title_mode && !death_menu;
    mouse_inventory_begin();
    backdrop_dirty=1;backdrop_shade=32;refresh_slots();
    options_ring=slot_menu=menu_action=binding_wait=new_game_menu=passport_shortcut=passport_save=0;menu_error[0]=0;
    inventory_keys=inventory_key_only=play.quest_request;inventory_ring_current[0]=inventory_ring_current[1]=inventory_ring_current[2]=0;play.quest_request=0;play.inventory.chosen=-1;
    if(death_menu){options_ring=1;inventory_keys=inventory_key_only=0;tomb_ring_init_options(&inventory_ring,2);}
    else if(!(inventory_keys?tomb_ring_init_keys(&inventory_ring,&play.inventory):tomb_ring_init(&inventory_ring,&play.inventory)))return;
    memcpy(menu_blocked_keys,held_keys,sizeof held_keys);
    ring_previous=inventory_ring;compass_previous=compass_angle;inventory_sound();inventory_open=1;inventory_stats=inventory_selected=0;inventory_input=0;inventory_accumulator=0;if(!vr_hand_ring())accumulator=0;
}
#include "../coop/tr1_coop_menu.inc"
static int crystal_poll(void){
    int action=(play.shooter.mode==TOMB_MODE_FPS?play.shooter.input:play.last_input)&64;
    if(play.shooter.mode==TOMB_MODE_VR){
        action=0;
        if(!vr.hands[0].weapon && !vr.hands[1].weapon)
            for(int h=0;h<2;h++)if(vr.input.hand[h].valid && vr.input.grip[h]>.6 &&
                vr.hands[h].pickup<0 && !vr.hands[h].anchored && !vr.hands[h].support)action=1;
    }
    if(!action)crystal_held=0;
    if(!action || crystal_held || inventory_open || title_mode || cinema_mode)return 0;
    int item=tomb_save_crystal_find(&play,&objects);if(item<0)return 0;
    crystal_held=1;
    open_save_passport(item,0);return 1;
}
#include "../ui/tr1_ring_draw.inc"
#include "../ui/tr1_hud.inc"
#include "../vr/preview_vr.h"
#include "../render/tr1_scene_draw.inc"
#ifdef TOMB_BUILD_TESTS
#include "../../../tests/interpolation_render.h"
#endif
static int capture(const char *);
#ifdef TOMB_BUILD_TESTS
#include "../../../tests/vr_render.h"
#endif
#ifdef TOMB_BUILD_TESTS
static int draw_frame(void);
#include "../../../tests/block_render.h"
#include "../../../tests/door_render.h"
#include "../../../tests/remaining_render.h"
#endif
/* Legacy saved values: DOS Low=0, DOS High=1, Full=2; PS1=3.
   Extend horizontal resolution for widescreen and correct non-square pixels. */
#include "../../shared/render/render_resolution.h"
static int draw_frame_composite(int include_ui){
 if(settings_detail==2){
  int ok=1;if(include_ui==2 || (include_ui && title_mode)){glViewport(0,0,width,height);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}else ok=draw();
  if(ok && include_ui)overlay();return ok;
 }
 static GLuint texture;int full_w=width,full_h=height;
 int base_w=settings_detail==3?384:settings_detail==1?640:320;
 int target=settings_detail==3?240:settings_detail==1?480:200;
 tomb_render_extent(full_w,full_h,base_w,target,&width,&height);
 render_pixel_scale=(double)width*full_h/(height*(double)full_w);
 int ok=1;
 if(include_ui==2 || (include_ui && title_mode)){glViewport(0,0,width,height);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}else ok=draw();
 int w=width,h=height,pw=1,ph=1;while(pw<w)pw*=2;while(ph<h)ph*=2;
 render_pixel_scale=1.0;
 /* Only backgrounds and inventory meshes share the world's raster.
    Text and HUD are drawn sharply at display resolution after enlargement. */
 if(ok && include_ui){width=full_w;height=full_h;overlay_pass=1;overlay();overlay_pass=0;width=w;height=h;}
 if(!texture)glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,pw,ph,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,w,h);
 width=full_w;height=full_h;glViewport(0,0,width,height);glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);glDisable(GL_ALPHA_TEST);glEnable(GL_TEXTURE_2D);glColor3f(1,1,1);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,width,0,height,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2i(0,0);glTexCoord2f((float)w/pw,0);glVertex2i(width,0);glTexCoord2f((float)w/pw,(float)h/ph);glVertex2i(width,height);glTexCoord2f(0,(float)h/ph);glVertex2i(0,height);glEnd();glDisable(GL_TEXTURE_2D);glEnable(GL_DEPTH_TEST);
 if(ok && include_ui){overlay_pass=2;overlay();overlay_pass=0;}return ok;
}
#ifdef TOMB_BUILD_TESTS
static int draw_frame(void){return draw_frame_composite(0);}
#include "../../../tests/water_render.h"
#include "../../../tests/jaw_render.h"
#endif

static int capture(const char *path) { return window_capture(path,width,height); }
#ifdef TOMB_BUILD_TESTS
#include "../../../tests/peru_render.h"
#include "../../../tests/folly_render.h"
#include "../../../tests/midas_render.h"
#endif
static unsigned menu_entries=0;
#include "../render/tr1_presentation.inc"
#include "../media/preview_media.h"
#include "../input/tr1_window_input.inc"
#ifdef TOMB_BUILD_TESTS
#include "../../../tests/frontend_test.h"
#include "../../../tests/details_menu.h"
#include "../../../tests/campaign_test.h"
#include "../../../tests/colour_options_render.h"
#include "../../../tests/autosave_switch_test.h"
#include "../../../tests/render_options_test.h"
#include "../../../tests/pickup_depth_render.h"
#include "../../../tests/pickup3d_render.h"
#include "../../../tests/original_review_test.h"
#include "../../../tests/consistent_weapons_test.h"
#include "../../../tests/gamepad_test.h"
#endif
static int jaw_diagnostic_tick(TombPlaytest *p,uint32_t input){
 if(!jaw_log){int health=p->lara.health,falling=p->lara.actor.flags&8,speed=p->lara.actor.fall_speed;uint32_t shots=p->pistols.shots;
  int ok=tomb_playtest_tick(p,input);pad_feedback(health,shots,falling,speed);return ok;}
 TombActor before=p->lara.actor;int health=p->lara.health;
 int f2=objects.items[2].actor.frame,f3=objects.items[3].actor.frame;
 unsigned touch2=objects.enemies->items[2].touch,touch3=objects.enemies->items[3].touch;
 int floor_state=objects.items[5].actor.current;
 int ok=tomb_playtest_tick(p,input);TombActor *a=&p->lara.actor;
 fprintf(jaw_log,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%u,%d,%d,%u,%u,%d\n",input,health,p->lara.health,before.x,before.y,before.z,before.yaw,before.animation,before.frame,before.flags,a->x,a->y,a->z,a->yaw,a->current,a->animation,a->frame,a->fall_speed,a->flags,f2,f3,touch2,touch3,floor_state);
 return ok;
}
#include "../vr/preview_launcher_xr.h"
#include "../ui/preview_launcher_tr1.h"
#ifdef TOMB_BUILD_TESTS
#include "../../../tests/tr1/tr1_window_input_test.inc"
#endif
int tr1_main(int argc,char **argv) {
    width=launcher_window.width;
    height=launcher_window.height;
    pad_defaults();
    int shotgun_test=0,city_test=0,combat_test=0,pickup_test=0,finish_test=0,select_level=0;
    char path[MAX_PATH],error[256]; const char *shot=NULL,*trace=NULL; double shot_time=0; int interest_test=0,quest_ui_test=0, simulate=0, ledge_test=0, fast_fall_test=0, jump_test=0, standing_test=0, grab_test=0, climb_test=0, pool_test=0, forward_test=0, vault_test=0,gym_test=0,render_test=0,slide_test=0,switch_test=0,hazard_test=0; uint32_t scripted_input=0;
#ifdef TOMB_BUILD_TESTS
    int window_input_test=0;
#endif
    const char *coop_address=NULL;int wolf_encounter=0;
    title_mode=argc==1;if(title_mode)caves=1;
    if(!launcher_window.window && !layout_prepare()){MessageBoxA(NULL,"Could not migrate the installation folders. Check for conflicting old and new folders or files in use. No existing destination was overwritten.","Tomb Raider Beyond",MB_OK|MB_ICONERROR);return 1;}source_scan();
    if(!source_available){MessageBoxA(NULL,"No supported game data was found. Run the installer to import an owned copy of Tomb Raider.","Tomb Raider Beyond",MB_OK|MB_ICONINFORMATION);return 1;}asset_path(path,"GYM.PHD");
    for(int i=1;i<argc;i++) {
        if(!strcmp(argv[i],"--title")){title_mode=1;caves=1;}
        else if(!strcmp(argv[i],"--vr")){launch_vr=1;title_mode=1;caves=1;}
        else if(!strcmp(argv[i],"--autosave-switch-test")){autosave_switch_test=front_test=caves=1;}
        else if(!strcmp(argv[i],"--frontend-test")){front_test=1;caves=1;}
        else if(!strcmp(argv[i],"--gamepad-test")){front_test=1;caves=1;}
        else if(!strcmp(argv[i],"--campaign-test"))lighting_test=1;
        else if(!strcmp(argv[i],"--colour-options-test") || !strcmp(argv[i],"--details-menu-test"))lighting_test=1;
        else if(!strcmp(argv[i],"--pickup3d-test") || !strcmp(argv[i],"--pickup-depth-test") || !strcmp(argv[i],"--lighting-test") || !strcmp(argv[i],"--render-options-test") || !strcmp(argv[i],"--original-review-test") || !strcmp(argv[i],"--consistent-weapons-test"))lighting_test=1;
        else if(!strcmp(argv[i],"--cutscene-resolution-test"))lighting_test=1;
        else if(!strcmp(argv[i],"--water-render-test"))water_render_test=1;
        else if(!strcmp(argv[i],"--interpolation-test"))interpolation_test=1;
        else if(!strcmp(argv[i],"--frontend-capture") && i+1<argc){front_capture=atoi(argv[++i]);title_mode=1;caves=1;}
        else if(!strcmp(argv[i],"--jaw-diagnostic")){jaw_diagnostic=1;level_number=7;caves=1;}
        else if(!strcmp(argv[i],"--jaw-render-test")){jaw_render_test=1;level_number=7;caves=1;}
        else if(!strcmp(argv[i],"--door-render-test"))door_render_test=1;
        else if(!strcmp(argv[i],"--block-render-test"))block_render_test=1;
        else if(!strcmp(argv[i],"--remaining-render-test"))remaining_render_test=1;
        else if(!strcmp(argv[i],"--media-test")){media_test=1;caves=1;level_number=1;}
        else if(!strcmp(argv[i],"--cutscene"))cutscene_only=1;
        else if(!strcmp(argv[i],"--fmv") && i+1<argc)movie_only=argv[++i];
        else if(!strcmp(argv[i],"--capture") && i+1<argc) shot=argv[++i];
        else if(!strcmp(argv[i],"--level-menu-test"))return level_picker(1)==UB_LAST_LEVEL && level_picker(2)==-1?0:2;
        else if(!strcmp(argv[i],"--level-menu"))select_level=1;
        else if(!strcmp(argv[i],"--level") && i+1<argc){
            char *end=NULL;long n=strtol(argv[++i],&end,10);
            if(!end || *end || n<0 || n>=LEVEL_CHOICE_COUNT)return 1;
            level_number=(int)n;caves=n!=0;
        }
        else if(!strcmp(argv[i],"--revival"))wolf_encounter=2;
        else if(!strcmp(argv[i],"--wolves"))wolf_encounter=1;
        else if(!strcmp(argv[i],"--coop-host"))coop_mode=1;
        else if(!strcmp(argv[i],"--coop-join") && i+1<argc){coop_mode=2;coop_address=argv[++i];}
        else if(!strcmp(argv[i],"--caves")){caves=1;level_number=1;}
        else if(!strcmp(argv[i],"--eidos-picture-test")){caves=1;level_number=1;}
        else if(!strcmp(argv[i],"--xr-probe") || !strcmp(argv[i],"--vr-render-test") || !strcmp(argv[i],"--vr-movie-test")){caves=1;level_number=1;}
        else if(!strcmp(argv[i],"--interest-test"))interest_test=1;
        else if(!strcmp(argv[i],"--quest-ui-test"))quest_ui_test=1;
        else if(!strcmp(argv[i],"--city")){caves=1;level_number=2;}
        else if(!strcmp(argv[i],"--city-test") && i+1<argc)city_test=atoi(argv[++i]);
        else if(!strcmp(argv[i],"--shotgun-test"))shotgun_test=1;
        else if(!strcmp(argv[i],"--pickup-test"))pickup_test=1;
        else if(!strcmp(argv[i],"--finish-test"))finish_test=1;
        else if(!strcmp(argv[i],"--combat-test") && i+1<argc) combat_test=atoi(argv[++i]);
        else if(!strcmp(argv[i],"--hazard-test") && i+1<argc) hazard_test=atoi(argv[++i]);
        else if(!strcmp(argv[i],"--switch-test") && i+1<argc) switch_test=atoi(argv[++i]);
        else if(!strcmp(argv[i],"--slide-test") && i+1<argc) slide_test=atoi(argv[++i]);
        else if(!strcmp(argv[i],"--render-test") && i+1<argc) render_test=atoi(argv[++i]);
        else if(!strcmp(argv[i],"--gym-test") && i+1<argc) gym_test=atoi(argv[++i]);
        else if(!strcmp(argv[i],"--pool-test")) pool_test=1;
        else if(!strcmp(argv[i],"--forward-test")) forward_test=1;
        else if(!strcmp(argv[i],"--vault-test") && i+1<argc) vault_test=atoi(argv[++i]);
#ifdef TOMB_BUILD_TESTS
        else if(!strcmp(argv[i],"--window-input-test")) window_input_test=1;
        else if(!strcmp(argv[i],"--stats-input-test")) window_input_test=4;
        else if(!strcmp(argv[i],"--combined-audio-test")) window_input_test=5;
        else if(!strcmp(argv[i],"--inventory-cursor-test"))window_input_test=3;
        else if(!strcmp(argv[i],"--default-bindings-test")) window_input_test=2;
#endif
        else if(!strcmp(argv[i],"--media-audio-test"))media_test=2;
        else if(!strcmp(argv[i],"--climb-test")) { climb_test=1; grab_test=1; }
        else if(!strcmp(argv[i],"--grab-test")) grab_test=1;
        else if(!strcmp(argv[i],"--standing-test")) standing_test=1;
        else if(!strcmp(argv[i],"--jump-test")) jump_test=1;
        else if(!strcmp(argv[i],"--fast-fall-test")) fast_fall_test=1;
        else if(!strcmp(argv[i],"--ledge-test")) ledge_test=1;
        else if(!strcmp(argv[i],"--simulate") && i+1<argc) simulate=atoi(argv[++i]);
        else if(!strcmp(argv[i],"--input") && i+1<argc) scripted_input=(uint32_t)strtoul(argv[++i],NULL,0);
        else if(!strcmp(argv[i],"--inventory-screen"))inventory_capture=1;
        else if(!strcmp(argv[i],"--ring-object") && i+1<argc)ring_object=atoi(argv[++i]);
        else if(!strcmp(argv[i],"--ring-test") && i+1<argc)ring_capture=atoi(argv[++i]);
        else if(!strcmp(argv[i],"--peru-test"))peru_test=1;
        else if(!strcmp(argv[i],"--folly-test"))folly_test=1;
        else if(!strcmp(argv[i],"--midas-test"))midas_test=1;
        else if(!strcmp(argv[i],"--transition-test"))transition_test=1;
        else if(!strcmp(argv[i],"--trace") && i+1<argc) trace=argv[++i];
        else if(!strcmp(argv[i],"--time") && i+1<argc) shot_time=atof(argv[++i]);
        else if(!strcmp(argv[i],"--distance") && i+1<argc) distance=atof(argv[++i]);
        else if(!strcmp(argv[i],"--orbit") && i+1<argc) { orbit=atof(argv[++i]); manual_camera=1; }
        else if(!strcmp(argv[i],"--follow-camera")) manual_camera=0;
        else if(!strcmp(argv[i],"--animation") && i+1<argc) animation=atoi(argv[++i]);
        else { MessageBoxA(NULL,"Usage: tomb_preview [--caves] [--capture image.ppm] [--time seconds] [--animation 0|1|11]","Preview",MB_ICONERROR); return 1; }
    }
    if(wolf_encounter && !coop_mode)return 1;
    if(coop_mode){
        if(argc!=(coop_mode==1?2:3)+(wolf_encounter!=0))return 1;
        caves=1;level_number=1;title_mode=0;
    }
    if(select_level){level_number=level_picker(0);if(level_number<0)return 0;caves=level_number!=0;home_from_level_select=level_number==0;}
    if((animation!=0 && animation!=1 && animation!=11) || !isfinite(shot_time) || shot_time<0 || !isfinite(orbit) || !isfinite(distance) || distance<600 || distance>5000) return 1;
    if(slide_test && (!caves || slide_test<1 || slide_test>2))return 1;
    if(caves) {
        if(render_test || gym_test || pool_test || forward_test || vault_test || climb_test || grab_test || standing_test || jump_test || fast_fall_test || ledge_test)return 1;
        game_level_path(path,level_number);campaign_selected=level_number>=UB_FIRST_LEVEL;
    }
    level=tomb_level_load(path,error,sizeof error);
    if(level)level->music_edition=music_source()==0?2:1;
    if(!level || !(visual=tomb_visual_load(level,error,sizeof error)) || !tomb_lara_start(level,&start)) {
        if(shot){FILE *failure=fopen("build/level-load-error.txt","w");if(failure){fprintf(failure,"%s: %s (level=%d visual=%d)\n",path,error,level!=NULL,visual!=NULL);fclose(failure);}}
        else MessageBoxA(NULL,error[0]?error:"Lara start data is unavailable.","Cannot load level",MB_ICONERROR); return 1;
    }
    snprintf(path,sizeof path,"%s/sine.bin",install_root);
    if(GetFileAttributesA(path)==INVALID_FILE_ATTRIBUTES)snprintf(path,sizeof path,"%s/work/reference-assets/sine.bin",install_root);
    FILE *sine_file=fopen(path,"rb");
    if(!sine_file || fread(sine_table,sizeof sine_table,1,sine_file)!=1) return 1;
    tomb_water_effect_init(&water_effect,sine_table,UINT32_C(0xd371f947));
    fclose(sine_file);
    room_rects=calloc(level->room_count,sizeof *room_rects);if(!room_rects)return 1;
    if(!tomb_objects_init(&objects,level,visual))return 1;
    if(!tomb_playtest_init(&play,level,sine_table,visual)) return 1;
    if(level_number==0){play.inventory.counts[0]=0;play.inventory.ammo[0]=0;}
    play.movement_only=caves;play.objects=caves?&objects:NULL;level_inventory=play.inventory;
    objects.progress->music.current_track=music_source()==0?0:tomb_music_level_track(level_number);
    if(interest_test){if(level_number!=1)return 1;interest_start();}
    if(city_test){if(level_number!=2 || city_test<1 || city_test>8 || !shot)return 1;city_start(city_test-1);}
    if(shotgun_test){if(!caves || !shot)return 1;tomb_inventory_add(&play.inventory,85);play.inventory.ammo[1]=120;play.requested_weapon=4;}
    if(pickup_test)pickup_start(0);
    if(finish_test)finish_start();
    if(combat_test){
        if(!caves || combat_test<1 || combat_test>6 || !shot)return 1;
        combat_start(combat_test<=3?combat_test+6:combat_test==4?19:18);
        if(combat_test==6){
            TombModel m;if(!tomb_visual_model(visual,18,&m))return 1;
            for(size_t j=0;j<objects.count;j++)if(objects.items[j].object==18 && objects.items[j].active){
                TombActor *a=&objects.items[j].actor;a->animation=(int16_t)(m.animation+6);a->frame=level->animations[a->animation].first_frame;a->current=a->goal=7;objects.enemies->items[j].touch=0x3000;
            }
        }
    }
    if(slide_test){if(!caves || slide_test<1 || slide_test>2 || !shot)return 1;slope_start(slide_test==2);}
    if(hazard_test){if(!caves || hazard_test<1 || hazard_test>3 || !shot)return 1;hazard_start(hazard_test-1);}
    if(switch_test){if(!caves || switch_test<1 || switch_test>3 || !shot)return 1;switch_start(switch_test-1);}
    if(render_test) {
        if(!shot || simulate<=0 || render_test<1 || render_test>2)return 1;
        play.lara.actor.x=render_test==1?44544:51712;
        play.lara.actor.y=render_test==1?-1280:1280;
        play.lara.actor.z=render_test==1?51000:40448;
        play.lara.actor.room=render_test==1?7:11;
        play.lara.actor.yaw=0;
    }
    if(ledge_test) {
        if(!shot || simulate<=0) return 1;
        play.lara.actor.x=36600; play.lara.actor.y=-1536;
    }
    if(fast_fall_test) {
        if(!shot || simulate<=0 || ledge_test) return 1;
        play.lara.actor.x=46592; play.lara.actor.y=-3000; play.lara.actor.z=41472; play.lara.actor.room=9;
        play.lara.actor.current=play.lara.actor.goal=29; play.lara.actor.animation=93; play.lara.actor.frame=1473;
        play.lara.actor.flags|=8;
    }
    if(jump_test || standing_test) {
        if(!shot || simulate<=0 || ledge_test || fast_fall_test) return 1;
        play.lara.actor.x=46592; play.lara.actor.y=0; play.lara.actor.z=37000; play.lara.actor.room=9; play.lara.actor.yaw=0;
    }
    if(standing_test) {
        /* Point each directional test into the same open corridor. */
        if(scripted_input==18) play.lara.actor.yaw=-32768;
        else if(scripted_input==24) play.lara.actor.yaw=-16384;
        else if(scripted_input==20) play.lara.actor.yaw=16384;
    }
    if(grab_test) {
        if(!shot || simulate<=0 || ledge_test || fast_fall_test || jump_test || standing_test) return 1;
        play.lara.actor.x=47616; play.lara.actor.y=1024; play.lara.actor.z=35940;
        play.lara.actor.room=9; play.lara.actor.yaw=-32768;
        if(climb_test) { play.lara.actor.x=50076; play.lara.actor.y=2560; play.lara.actor.z=39424; play.lara.actor.yaw=16384; }
    }
    if(pool_test) pool_start();
    if(forward_test) {
        play.lara.actor.x=47616;play.lara.actor.y=768;play.lara.actor.z=38140;play.lara.actor.room=9;play.lara.actor.yaw=-32768;
    }
    if(vault_test) {
        if(vault_test<1 || vault_test>3) return 1;
        const int pos[3][5]={{42908,-1280,52736,7,16384},{49664,2560,40860,9,0},{47616,1024,35940,9,-32768}};
        const int *v=pos[vault_test-1];play.lara.actor.x=v[0];play.lara.actor.y=v[1];play.lara.actor.z=v[2];play.lara.actor.room=(int16_t)v[3];play.lara.actor.yaw=(int16_t)v[4];
    }
    if(gym_test) {
        if(!shot || simulate<=0 || gym_test<1 || gym_test>3)return 1;
        TombActor *a=&play.lara.actor;
        if(gym_test==1){a->x=46592;a->y=-5400;a->z=41472;a->room=9;a->current=a->goal=29;a->animation=93;a->frame=1473;a->flags|=8;}
        if(gym_test==2){a->x=40448;a->y=4800;a->z=60928;a->room=14;a->current=a->goal=13;a->animation=108;a->frame=1736;play.lara.water_status=1;play.lara.air=0;play.lara.health=5;}
        if(gym_test==3){a->x=50688;a->y=0;a->z=46592;a->room=9;}
    }
    pose_mode=shot && !simulate && !interpolation_test;
    if(simulate<0 || simulate>100000) return 1;
    FILE *log=trace?fopen(trace,"w"):NULL;
    if(trace && !log) return 1;
    if(log) fprintf(log,"tick,x,y,z,yaw,state,animation,frame,blocked,flags,fall_speed,health,water,pitch,air\n");
    int climb_done=0,vault_started=0;
    if(!manual_camera && !pose_mode) update_camera(1.0/30);
    for(int tick=0;tick<simulate;tick++) {
        unsigned new_input=city_test==1 && tick<45?64:combat_test?(tick==0?32:scripted_input):switch_test?(tick==0?64:scripted_input):pool_test?(play.lara.water_status==0?(tick<35?1:0):play.lara.water_status==1?18:65):forward_test?(tick<20?1:tick<40?81:64):vault_test?(vault_started?64:65):scripted_input;
        tomb_playtest_tick(&play,grab_test?(tick<15?80:tick<75?64:climb_test && !climb_done && tick<200?scripted_input:0):standing_test?(tick<15?scripted_input:0):jump_test?(tick<20?1:tick<40?17:0):new_input);
        water_particles_tick();
        if(!manual_camera) update_camera(1.0/30);
        const TombActor *a=&play.lara.actor;
        if(vault_test && (a->current==19 || a->current==28)) vault_started=1;
        if(climb_test && tick>75 && a->current==2) climb_done=1;
        if(log) fprintf(log,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%d,%d,%d,%d,%d\n",tick,a->x,a->y,a->z,a->yaw,a->current,a->animation,a->frame,play.blocked,a->flags,a->fall_speed,play.lara.health,play.lara.water_status,play.lara.pitch,play.lara.air);
    }
    if(log) fclose(log);
#ifdef TOMB_BUILD_TESTS
    const LauncherWindow before_handoff=launcher_window;
#endif
    HWND window=window_attach_game(window_proc,width,height);
    if(!window) return 1;
    /* The launcher window already received WM_CREATE before this procedure
       was installed. Register on TR1 entry for both reused and new windows. */
    if(!raw_mouse_register(window)){
        fprintf(stderr,"TR1 mouse input registration failed: Windows error %lu\n",(unsigned long)GetLastError());return 1;
    }
#ifdef TOMB_BUILD_TESTS
    if(window_input_test)return tr1_window_input_test(window,window_input_test);
#endif
    if(quest_ui_test){
        if(level_number!=2)return 2;
        for(int variant=0;variant<2;variant++){
            city_start(5+variant);
            if(!tomb_playtest_tick(&play,64) || !play.quest_request)return 3;
            inventory_begin();for(int t=0;t<20;t++)inventory_tick(0);
            if(!inventory_keys || !inventory_open || inventory_ring.count!=1)return 4;
            /* Exercise the configured Action key as well as Enter. */
            SendMessageA(window,WM_KEYDOWN,variant?VK_RETURN:bindings[8],1);inventory_tick(inventory_input);inventory_input=0;
            for(int t=0;t<100 && inventory_open;t++)inventory_tick(0);
            if(inventory_open || play.inventory.chosen!=(variant?114:133))return 5;
            for(int t=0;t<180;t++)if(!tomb_playtest_tick(&play,0))return 6;
            if(!objects.doors[variant?78:8].open)return 7;
        }
        city_start(5);inventory_begin();for(int t=0;t<20;t++)inventory_tick(0);
        SendMessageA(window,WM_KEYDOWN,VK_NUMPAD8,1);inventory_tick(inventory_input);inventory_input=0;
        for(int t=0;t<30;t++)inventory_tick(0);
        if(!inventory_keys || inventory_ring.motion.status!=1 || inventory_ring.radius!=688 || inventory_ring.pitch)return 8;
        SendMessageA(window,WM_KEYDOWN,VK_NUMPAD2,1);inventory_tick(inventory_input);inventory_input=0;
        for(int t=0;t<30;t++)inventory_tick(0);
        if(inventory_keys || inventory_ring.motion.status!=1 || inventory_ring.radius!=688 || inventory_ring.pitch)return 9;
        DestroyWindow(window);return 0;
    }
    display_size(window);
    if(!window_bind_gl())return 1;
    HDC dc=launcher_window.dc;
    glEnable(GL_DEPTH_TEST); glAlphaFunc(GL_GREATER,.5f); glClearColor(0,0,0,1);
    if(!make_tiles())return 1;
    if(strstr(GetCommandLineA(),"--xr-probe")){int available=xr_open();FILE *report=fopen("build/xr-probe.txt","w");if(report){fprintf(report,"OpenGL: %s\nOpenXR session: %s\n%s\n",glGetString(GL_VERSION),available?"created":"unavailable",xr.error);fclose(report);}xr_close();return available?0:2;}
#ifdef TOMB_BUILD_TESTS
    if(strstr(GetCommandLineA(),"--eidos-picture-test"))return play_eidos_picture(1)?0:2;
    if(strstr(GetCommandLineA(),"--vr-render-test"))return vr_render_check()?0:2;
    if(jaw_render_test)return jaw_render_check()?0:2;
    if(door_render_test)return door_render_check()?0:2;
    if(block_render_test)return block_render_check()?0:2;
    if(remaining_render_test)return remaining_render_check()?0:2;
#endif
    if(strstr(GetCommandLineA(),"--vr-movie-test"))return play_movie("LIFT",1)?0:2;
    if(media_test){
        if(!media_audio_check())return 7;
        if(media_test==2)return 0;
        static const char *names[]={"CAFE","CANYON","CORE","END","ESCAPE","LIFT","MANSION","PRISON","PYRAMID","SNOW","VISION"};
        for(int i=0;i<11;i++)if(!play_movie(names[i],1))return 2;
        objects.progress->complete=1;
        for(int sequence=1;sequence<=4;sequence++){
            if(!play_cutscene_sequence(1,sequence) || !cinematic_pixels)return 3;
            int best=0,dist=INT_MAX;
            for(int i=0;i<256;i++){int d=0;for(int c=0;c<3;c++){int delta=(cinematic_pixels[c]>>3)*255/31-cinematic_palette[3*i+c]*255/63;d+=delta*delta;}if(d<dist){dist=d;best=i;}}
            int saved_colour=settings_full_colour;
            for(int full=visual->rgba_tiles!=NULL;full<=1;full++){
                settings_full_colour=full;
                backdrop_dirty=1;overlay();
                unsigned char pixel[3];glReadPixels(0,0,1,1,GL_RGB,GL_UNSIGNED_BYTE,pixel);
                for(int c=0;c<3;c++){
                    int expected=full?cinematic_pixels[c]/2:cinematic_palette[3*frontend_dark_index(cinematic_palette,cinematic_light,best)+c]*255/63;
                    if(pixel[c]!=expected){fprintf(stderr,"Cutscene %d full=%d channel %d expected %d got %d\n",sequence,full,c,expected,pixel[c]);return 8;}
                }
            }
            settings_full_colour=saved_colour;
        }
        objects.progress->complete=0;free(cinematic_pixels);cinematic_pixels=NULL;
        if(!play_ending(1)){FILE *f=fopen("build/late-media-failure.txt","w");if(f){fprintf(f,"credits failed\n");fclose(f);}return 3;}
        int old_pause=paused,old_inventory=inventory_open;media_busy=1;media_skip=0;
        window_proc(window,WM_KEYDOWN,'P',1);window_proc(window,WM_KEYDOWN,'R',1);window_proc(window,WM_KEYDOWN,'E',1);
        if(paused!=old_pause || inventory_open!=old_inventory || media_skip)return 5;
        window_proc(window,WM_KEYDOWN,VK_ESCAPE,1);if(!media_skip)return 6;media_end();
        return draw()?0:4;
    }
#ifdef TOMB_BUILD_TESTS
    if(peru_test)return peru_render_check()?0:2;
    if(folly_test)return folly_render_check()?0:2;
    if(midas_test)return midas_render_check()?0:2;
    if(strstr(GetCommandLineA(),"--consistent-weapons-test"))return consistent_weapons_check()?0:2;
    if(strstr(GetCommandLineA(),"--original-review-test"))return original_review_check()?0:2;
    if(strstr(GetCommandLineA(),"--render-options-test"))return render_options_check()?0:2;
    if(strstr(GetCommandLineA(),"--pickup3d-test"))return pickup3d_check()?0:2;
    if(strstr(GetCommandLineA(),"--pickup-depth-test"))return pickup_depth_check()?0:2;
    if(strstr(GetCommandLineA(),"--details-menu-test"))return details_menu_check()?0:2;
    if(strstr(GetCommandLineA(),"--colour-options-test"))return colour_options_check()?0:2;
    if(strstr(GetCommandLineA(),"--cutscene-resolution-test")){
        objects.progress->complete=1;
        for(int detail=0;detail<4;detail++){
            settings_detail=detail;
            for(int sequence=1;sequence<=4;sequence++){
                if(!play_cutscene_sequence(1,sequence) || !cinematic_pixels)return 2;
            }
        }
        fprintf(stderr,"PASS: all four cutscenes at all four resolutions, final backdrop matches displayed frame\n");return 0;
    }
    if(strstr(GetCommandLineA(),"--campaign-test"))return campaign_check()?0:2;
    if(lighting_test)return lighting_render_check()?0:2;
    if(water_render_test)return water_render_check()?0:2;
    if(interpolation_test){int passed=interpolation_render_check();if(passed && shot)passed=capture(shot);return passed?0:2;}
#endif
    if(!frontend_assets())return 1;
#ifdef TOMB_BUILD_TESTS
    if(strstr(GetCommandLineA(),"--gamepad-test"))return gamepad_check()?0:2;
#endif
    if(!shot && !front_test){settings_read();if(!coop_mode)settings_write();}
    if(!shot && !front_test)pad_init();
    display_size(window);
#ifdef TOMB_BUILD_TESTS
    if(autosave_switch_test)return autosave_switch_check()?0:2;
    if(front_test)return frontend_check()?0:2;
#endif
    if(title_mode)frontend_title();
    if(front_capture && front_capture!=8){
        for(int t=0;t<32;t++)inventory_tick(0);
        if(front_capture>=3 && front_capture<=5){int object=front_capture==3?95:front_capture==4?96:97;while(inventory_ring.items[inventory_ring.current].object!=object){inventory_tick(TOMB_RING_RIGHT);for(int t=0;t<32;t++)inventory_tick(0);}}
        if(front_capture>1){inventory_tick(TOMB_RING_SELECT);for(int t=0;t<90;t++)inventory_tick(0);}
        if(front_capture==7){
            if(inventory_ring.items[0].frame==14){inventory_tick(TOMB_RING_RIGHT);for(int t=0;t<30;t++)inventory_tick(0);}
            inventory_tick(TOMB_RING_SELECT);
        }
        if(front_capture==6){
            if(!load_game_level(1,0,NULL))return 2;
            inventory_begin();for(int t=0;t<32;t++)inventory_tick(0);inventory_tick(32);for(int t=0;t<32;t++)inventory_tick(0);
            inventory_tick(TOMB_RING_SELECT);for(int t=0;t<90;t++)inventory_tick(0);
            inventory_tick(TOMB_RING_SELECT);slot_current=15;
        }
    }
    if(transition_test) {
        int expected_level=level_number+1;
        if(level_number==2 || level_number==3){finish_start();if(!tomb_playtest_tick(&play,0) || !objects.progress->complete)return 2;}
        else if(level_number>=4)objects.progress->complete=1;
        tomb_inventory_add(&play.inventory,93);tomb_inventory_add(&play.inventory,89);play.lara.health=400;
        play.inventory.quest[4]=1;play.inventory.ticks=900;play.inventory.pickups=3;
        if(expected_level>=3)SendMessageA(window,WM_KEYDOWN,VK_RETURN,1);
        else if(!load_next_level())return 2;
        if(level_number!=expected_level || play.inventory.quest[4] || play.inventory.ticks || play.inventory.pickups || play.inventory.counts[9]!=1 || play.inventory.counts[5]!=1 || play.lara.health!=1000 || objects.progress->secrets)return 2;
        for(int t=0;t<120;t++)if(!tomb_playtest_tick(&play,t<60?1:0))return 2;
        update_camera(1.0/30);
    }
    if(inventory_capture || ring_capture>=0){
        inventory_begin();int frames=ring_capture>=0?ring_capture:32;
        for(int t=0;t<frames;t++)inventory_tick(t==32?(ring_object==72?0:ring_object==108?TOMB_RING_RIGHT:TOMB_RING_LEFT):t==50?TOMB_RING_SELECT:0);
    }

    if(!shot) {
        if(!sound_output && tomb_sound_bank_load(&sound_bank,level)) {
            tomb_sound_init(&sound_mixer,&sound_bank);
            sound_output=tomb_sound_output_open(&sound_mixer);
            tomb_sound_init(&ring_sound_mixer,&sound_bank);ring_sound_output=tomb_sound_output_open(&ring_sound_mixer);
        }
        if(!sound_output || !ring_sound_output)sound_failed=1;
        if(!launcher_window.fullscreen)toggle_fullscreen(window);
        ShowWindow(window,SW_SHOW);
    }
    /* An idle, unfocused window still needs a regularly dispatched message. */
    SetTimer(window,1,500,NULL);
    if(cutscene_only)return play_cutscene(0)?0:2;
    if(movie_only)return play_movie(movie_only,0)?0:2;
    if(launch_vr && !xr_open()){
        MessageBoxA(window,xr.error,"Virtual Reality unavailable",MB_OK|MB_ICONWARNING);
        launch_vr=0;
    }
#ifdef TOMB_BUILD_TESTS
    if(getenv("TRB_LAUNCHER_HANDOFF_TEST")){
        int passed=window==before_handoff.window && wglGetCurrentContext()==before_handoff.context && dc==before_handoff.dc
            && level && visual && title_mode && inventory_open && sound_output && ring_sound_output
            && (WNDPROC)GetWindowLongPtrA(window,GWLP_WNDPROC)==window_proc;
        UINT device_count=0;int mouse_registered=0;
        if(GetRegisteredRawInputDevices(NULL,&device_count,sizeof(RAWINPUTDEVICE))!=UINT_MAX && device_count){
            RAWINPUTDEVICE *devices=calloc(device_count,sizeof *devices);
            if(devices){
                UINT read=GetRegisteredRawInputDevices(devices,&device_count,sizeof *devices);
                if(read!=UINT_MAX)for(UINT j=0;j<read;j++)if(devices[j].usUsagePage==1 && devices[j].usUsage==2 && devices[j].hwndTarget==window)mouse_registered=1;
                free(devices);
            }
        }
        passed=passed && mouse_registered;
        if(passed)passed=draw_frame_composite(1);
        fprintf(stderr,"Launcher to TR1 handoff: %s\n",passed?"PASS":"FAIL");
        return passed?0:2;
    }
#endif
    if(title_mode && !shot && !front_test && !front_capture){play_eidos_picture(0);if(running)play_movie("CORE",0);if(running)play_movie("ESCAPE",0);if(running)play_movie("CAFE",0);}
    if(jaw_diagnostic){
        if(!load_game_level(7,0,NULL) || !tomb_save_read("dist/caves-playtest-92/saves/slot02.tsv",7,&play,&objects,&camera,&level_inventory))return 2;
        play.lara.health=play.water.health=play.movement.health=1000;
        play.gameplay_options&=~(uint32_t)TOMB_AUTOSAVE;
        title_mode=inventory_open=paused=0;camera.ready=0;render_reset();update_camera(1.0/30);if(!render_capture())return 2;
        char log_path[128];snprintf(log_path,sizeof log_path,"build/jaw-live-%lu.csv",(unsigned long)GetTickCount());jaw_log=fopen(log_path,"w");if(!jaw_log)return 2;
        fputs("input,hp_before,hp_after,x_before,y_before,z_before,yaw_before,anim_before,frame_before,flags_before,x_after,y_after,z_after,yaw_after,state_after,anim_after,frame_after,fall_speed_after,flags_after,gate2_frame,gate3_frame,gate2_touch,gate3_touch,floor_state\n",jaw_log);
    }
    if(coop_mode){
        if(!tomb_playtest_init(&partner,level,sine_table,visual))return 1;
        partner.objects=&objects;partner.movement_only=1;
        caves_coop_init(&coop,coop_mode==1?&play:&partner,coop_mode==2?&play:&partner);
        if(wolf_encounter){
            if(!caves_coop_wolf_start(&coop,sine_table) || (wolf_encounter==2 && !caves_coop_pickup_start(&coop))){MessageBoxA(window,"Could not start the Caves wolf encounter.","Caves LAN",MB_OK);return 1;}
            camera.ready=0;render_reset();update_camera(1.0/30);
        }
        if(!verify_coop_build())return 1;
        coop_signature=caves_hash(build_signature+(unsigned)wolf_encounter,level->file_data,level->file_size);
        if(!coop_lan_open(coop_address)){
            MessageBoxA(window,coop_lan_error(),"Caves LAN",MB_OK);coop_lan_close();return 1;
        }
        SetWindowTextA(window,coop_mode==1?"Caves - Waiting for Client... (Esc to cancel)":"Caves - Connecting to host... (Esc to cancel)");
    }
    LARGE_INTEGER frequency,last,now; QueryPerformanceFrequency(&frequency); QueryPerformanceCounter(&last);
    int ok=1,was_suspended=1;ring_previous=inventory_ring;ring_interpolate=1;
    while(running) {
        display_size(window);
        if(menu_session && !coop_mode)menu_coop_poll(window);
        if(!menu_session && !coop_mode)autosave_poll();
        MSG msg;
        while(PeekMessage(&msg,NULL,0,0,PM_REMOVE)) { TranslateMessage(&msg); DispatchMessage(&msg); }
        QueryPerformanceCounter(&now); double dt=(double)(now.QuadPart-last.QuadPart)/frequency.QuadPart; last=now;
        if(dt>.1) dt=.1;
        if(paused)advance_pause_fade(dt);
        else elapsed+=dt;
        if(play.shooter.mode==TOMB_MODE_VR && !xr.instance){
            if(!xr_open()){MessageBoxA(window,xr.error,"Virtual Reality unavailable",MB_OK|MB_ICONWARNING);tomb_shooter_start(&play,0);frontend_title();}
        }
        TombVrInput vr_input={0};
        if(xr.instance){
            xr_begin(&vr_input);
            if(xr.reset){tomb_vr_reset(&vr,&play);xr.reset=0;}
            vr_ring_release(&vr_input);
            vr_menu_input(&vr_input,dt);
            int hold=paused || inventory_pauses() || title_mode || objects.progress->complete || xr.state!=XR_SESSION_STATE_FOCUSED;
            int old_hover[2]={vr.hands[0].hover,vr.hands[1].hover};
            vr.deadzone=settings_vr_deadzone/100.0;
            vr.gym_hands=!caves;tomb_vr_frame(&vr,&play,&vr_input,dt,hold);
            for(int h=0;h<2;h++)if(vr.hands[h].hover>=0 && vr.hands[h].hover!=old_hover[h])xr_feedback(h,.25f);
            if(vr.menu_request && !inventory_open)inventory_begin();
        }
        int focused=xr.instance?xr.state==XR_SESSION_STATE_FOCUSED:GetActiveWindow()==window;
        pad_frame(dt,focused);
        int suspended=paused || inventory_pauses() || title_mode || objects.progress->complete || !focused;
        if(!shot && !pose_mode && !suspended){
            if(was_suspended)render_reset();
            if(!render_tick){
                if(camera.ready){memcpy(camera.previous_eye,camera.eye,sizeof camera.eye);memcpy(camera.previous_target,camera.target,sizeof camera.target);}
                if(!render_capture()){ok=0;break;}
            }
        }
        if(!suspended && !title_mode && level_name_time>0)level_name_time=fmax(0,level_name_time-dt);
        if(focused && detail_notice_time>0)detail_notice_time=fmax(0,detail_notice_time-dt);
        mouse_update(window,suspended);
        was_suspended=suspended;
        if(coop_mode){
            accumulator=fmin(accumulator+dt,0.1);
            if(accumulator>=1.0/30){
                uint32_t inputs[2];int me=coop_mode-1;
                int result=coop_lan_frame(coop_signature,caves_coop_digest(&coop),
                    coop_pack_request|(focused && !inventory_open && play.lara.health>0?(game_input()|(draw_requested?32u:0u)):0),&inputs[me],&inputs[1-me]);
                if(result<0){if(menu_session){menu_coop_leave(window,coop_lan_error());continue;}MessageBoxA(window,coop_lan_error(),"Caves LAN",MB_OK);break;}
                if(result>0){
                    if(!coop_connected){
                        coop_connected=1;render_reset();
                        char caption[180];snprintf(caption,sizeof caption,"%s - %s",custom_campaign_id?"Custom Level":game_level_name(level_number),me?"Laura Cruz (Client)":"Lara Croft (Host)");
                        SetWindowTextA(window,caption);
                    }
                    if(!caves_coop_tick(&coop,inputs,me)){ok=0;break;}
                    coop_pack_request&=~inputs[me];
                    if(play.lara.health<=0 && inventory_open){inventory_open=inventory_stats=0;backdrop_dirty=1;}
                    draw_requested=0;water_particles_tick();if(sound_output)sound_tick();
                    update_camera(1.0/30);if(!render_capture()){ok=0;break;}
                    accumulator-=1.0/30;
                    if(objects.progress->complete){
                        if(menu_session){menu_coop_leave(window,"Level complete.");continue;}
                        MessageBoxA(window,"Caves complete.","Caves LAN",MB_OK);break;
                    }
                }else accumulator=1.0/30;
            }
        }else if(!shot && !pose_mode && !paused && !inventory_pauses() && !objects.progress->complete && focused) {
            uint32_t input=game_input();
            accumulator+=dt;
            while(accumulator>=1.0/30.0) { if(play.lara.health<=0 && tomb_death_menu_due(play.dead_ticks,input)){death_menu=1;inventory_begin();break;} if(play.shooter.mode==TOMB_MODE_VR?tomb_vr_tick(&vr,&play):jaw_diagnostic_tick(&play,input|(draw_requested?32:0))){water_particles_tick();if(sound_output)sound_tick();}draw_requested=0;if(frontend_home_complete())break;if(objects.progress->complete)backdrop_dirty=1; update_camera(1.0/30); if(!render_capture()){ok=0;running=0;break;} autosave_poll(); accumulator-=1.0/30.0; if(crystal_poll())break; if(play.quest_request){death_menu=play.lara.health<=0;inventory_begin();break;} }
        } else accumulator=0;
        if(!shot && inventory_open && focused) {
            inventory_accumulator+=dt;
            while(inventory_accumulator>=1.0/30.0 && inventory_open) {
                unsigned input=inventory_input;inventory_input=0;
                if(inventory_ring.motion.status==1){
                    for(unsigned k=1;k<256;k++)if(held_keys[k] && !menu_blocked_keys[k])input|=tr1_menu_key(k)&(TOMB_RING_LEFT|TOMB_RING_RIGHT);
                }
                inventory_tick(input);inventory_accumulator-=1.0/30.0;
            }
        } else inventory_accumulator=0;
        if(!shot && !pose_mode && !paused && !inventory_pauses() && !objects.progress->complete && focused)camera_alpha=accumulator*30;
        if(!shot) {
            int suspended=paused || inventory_pauses() || objects.progress->complete || !focused;
            audio_update(suspended,dt);
            if(sound_output && !tomb_sound_output_update(sound_output,suspended))sound_failed=1;
            if(ring_sound_output && !tomb_sound_output_update(ring_sound_output,!focused))sound_failed=1;
        }
        if(!shot && !title_mode && !coop_mode && (level_number==4 || level_number==9 || level_number==14) && objects.progress->complete && !cutscene_seen){
            cutscene_seen=1;if(level_number==14)play_movie("PRISON",0);if(!play_cutscene_sequence(0,level_number==4?1:level_number==9?2:level_number==13?3:4))MessageBoxA(window,"Could not play cinematic. Check converted CUT1-CUT4 levels and audio assets.","Tomb Raider Beyond",MB_OK|MB_ICONWARNING);
            backdrop_dirty=1;QueryPerformanceCounter(&last);
        }
        /* Preserve completion cinematics, then advance without drawing statistics. */
        if(!shot && running && !title_mode && !paused && focused && objects.progress->complete &&
           (play.gameplay_options&TOMB_SKIP_STATS)){
            if(xr.begun)xr_end(0,0);
            if(!load_next_level()){ok=0;break;}
            QueryPerformanceCounter(&last);continue;
        }
        if(!shot && !xr.instance && !focused && (title_mode || IsIconic(window))){
            MsgWaitForMultipleObjectsEx(0,NULL,16,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            continue;
        }
        if(shot) elapsed=shot_time;
        if(!draw_frame_composite(1)) { ok=0; break; }
        for(int h=0;h<2;h++)if(vr.fired[h]){xr_feedback(h,.65f);vr.fired[h]=0;}
        if(!vr_render()){ok=0;break;}
        if(shot) { ok=capture(shot); break; }
        display_present(dc);
        finish_pause_frame();
        /* Active rendering is paced by VSync, the chosen cap or the XR runtime.
           Sleep(1) can last a full scheduler tick and impose an unintended cap. */
        if(!focused && !xr.instance){
            MsgWaitForMultipleObjectsEx(0,NULL,16,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        }
    }
    if(jaw_log){fclose(jaw_log);jaw_log=NULL;}
    KillTimer(window,1);
    if(coop_mode || menu_session)coop_lan_close();
    int return_in_vr=xr.instance!=XR_NULL_HANDLE;
    tr1_lightning_reset();pad_close();xr_close();mouse_release();render_reset();frontend_free();audio_stop();
    tomb_sound_output_close(ring_sound_output);tomb_sound_output_close(sound_output);tomb_sound_bank_free(&sound_bank);
    glDeleteTextures((GLsizei)visual->tile_count,font_tiles);free(font_tiles);glDeleteTextures((GLsizei)(visual->tile_count*2+2),tiles); free(tiles);
    glDeleteTextures(1,&reflection_scene);
    glDeleteTextures(2,shadow_textures);
    light_DeleteProgram(shade_program);
    launcher_window_close();
    free(room_rects);tomb_objects_free(&objects);tomb_visual_free(visual); tomb_level_free(level);
    if(ok && return_to_game_selection)return launcher_restart(return_in_vr);
    return ok?0:1;
}
