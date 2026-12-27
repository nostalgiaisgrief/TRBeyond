#include "../modes/tr2_shooter.h"
#include "../render/tr2_transparency.h"
#include "../render/tr2_room_priority.h"
/* TR2 level runtime. Behaviour authority: PC/Tomb2.exe fd9c91d1... .
 * The abandoned viewer supplies renderer research, not application/menu policy. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include "../../shared/render/shooter_crosshair.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "tr2_level_runtime.h"
#include "../ai/tr2_enemy.h"
#include "../ui/tr2_assault.h"
#include "../render/tr2_water_visual.h"
#include "../render/tr2_water_style.h"
#include "../audio/tr2_audio.h"
#include "../render/tr2_presentation.h"
#include "../world/tr2_world.h"
#include "../../shared/render/render_interpolation.h"
#include "../render/render_transform.h"
#include "../render/tr2_render_bounds.h"
#include "../render/tr2_resolution.h"
#include "../../shared/render/render_distance.h"
#include "../render/tr2_texture.h"
#include "../render/tr2_reflection_gl.h"
static Tr2Level *level;
static char level_name_caption[128];
static int level_name_ticks;
void tr2_home_level_name(const char *name,double seconds){
    snprintf(level_name_caption,sizeof level_name_caption,"%s",name);
    level_name_ticks=(int)lround(seconds*30);
}
static int texture_filtering=1;
static int draw_distance_setting;
static double level_max_distance=20480;
void tr2_home_draw_distance(int setting){draw_distance_setting=setting>=0 && setting<DRAW_DISTANCE_COUNT?setting:DRAW_ORIGINAL;}
static double render_far_distance(void){return draw_distance_setting?level_max_distance:20480;}
static void init_draw_distance(void){
    double lo[3]={INFINITY,INFINITY,INFINITY},hi[3]={-INFINITY,-INFINITY,-INFINITY};
    for(uint32_t i=0;i<level->room_count;i++){
        const Tr2Room *r=level->rooms+i;
        double a[3]={r->x,r->top,r->z},b[3]={(double)r->x+r->nx*1024,r->bottom,(double)r->z+r->nz*1024};
        for(int k=0;k<3;k++){lo[k]=fmin(lo[k],a[k]);hi[k]=fmax(hi[k],b[k]);}
    }
    level_max_distance=tomb_render_max_distance(lo,hi);
}
static int resolution_setting;
static double render_pixel_scale=1;
static TombRenderSurface resolution_surface;
static TombRenderSurface aspect_surface;
static int force43;
static int water_style;
static int gun_flare_style;
static int texture_effects;
void tr2_home_texture_effects(int style){texture_effects=style==1;}
void tr2_home_gun_flare_style(int style){gun_flare_style=style==1;}
static uint8_t *water_faces[1024];
static uint8_t *room_priority[1024];
static int priority_flip;
static int water_faces_flip;
void tr2_home_water_style(int style){water_style=style>=0 && style<TR2_WATER_STYLE_COUNT?style:0;}
void tr2_home_force43(int enabled){force43=!!enabled;}
void tr2_home_resolution(int setting){resolution_setting=setting>=0 && setting<=3?setting:0;}
#define PI 3.14159265358979323846
static Tr2World world;
static Tr2Actor actor;
static int campaign_home_exit,session_level,quick_draw;
int tr2_home_campaign_exit(void){return campaign_home_exit;}
static int cutscene,cut1_laptop,cut3_grips,scene_yaw,cut_pistol_hands,cut_lara_swapped;
static unsigned *cut_meshes;
void tr2_level_cut_angle(int angle){scene_yaw=angle;}
static Tr2CampaignTotals prior_totals;
static Tr2Inventory carry_inventory;
static Tr2Combat carry_combat;
static Tr2Customisation carry_custom;
static int autosave_due,progression_counts[33];
static void autosave_inventory(int initial){
    if(!(level->custom.options&TR2_AUTOSAVE))return;
    for(int id=174;id<=206;id++){
        if(!((id>=174 && id<=177) || (id>=193 && id<=196) || id>=205))continue;
        int count=world.inventory->count[id];
        if(!initial && count!=progression_counts[id-174])autosave_due=1;
        progression_counts[id-174]=count;
    }
}
int tr2_level_take_autosave(void){
    int due=autosave_due;
    autosave_due=0;
    return due && actor.control.health>0 && !world.finished && !cutscene;
}
const Tr2World *tr2_level_world(void){return &world;}
void tr2_level_skip(void){
    for(unsigned i=0;i<world.count;i++){
        if(world.objects[i].id!=262)continue;
        tr2_start_shower(level,&world,&world.objects[i],&actor);
        return;
    }
    world.finished=1;
}
int tr2_level_finished(void){return world.finished;}
int tr2_level_keys_requested(void){int request=world.inventory_request;world.inventory_request=0;return request;}
void tr2_level_give(int id){tr2_give_weapon(&world,id);}
int tr2_level_use(int item,int request){
    int result=tr2_inventory_use(&world,&actor,item);
    if(result && request>=2 && (unsigned)(request-2)<world.count){
        /* The original ring returns inside the contact handler (4389cb,
           438c0e). Finish that contact before accepting movement again. */
        Tr2Object *o=&world.objects[request-2];
        if(o->id>=201 && o->id<=204)tr2_key_use(level,&world,o,&actor,TR2_ACTION);
        else if(o->id>=182 && o->id<=185)tr2_puzzle_use(level,&world,o,&actor,TR2_ACTION);
        else tr2_detonator_use(level,&world,o,&actor,TR2_ACTION);
        world.inventory->selected=-1;
    }
    if(result==116)tr2_home_menu_sound(result);
    return result;
}
int tr2_quick_weapon(int item){
    if(!level || world.cinematic_active || actor.extra_animation || actor.control.health<=0)return 0;
    if(!tr2_level_use(item,0))return 0;
    quick_draw=!tr2_shooter.mode && !actor.gun_status && world.combat->weapon==world.combat->requested;
    return 1;
}
void tr2_level_sunset(int enabled){level->sunset=enabled;}
void tr2_level_rewards(const int rewards[27]){memcpy(world.rewards,rewards,sizeof world.rewards);}
void tr2_level_remember(void){carry_inventory=*world.inventory;carry_combat=*world.combat;carry_custom=level->custom;
    if((carry_custom.options&TR2_CONSISTENT_WEAPONS) && carry_combat.weapon>=4 && carry_combat.weapon<=7 && (carry_combat.meshes&2))carry_combat.back_weapon=carry_combat.weapon;
}
void tr2_level_completed_stats(Tr2Inventory *inventory,Tr2Combat *combat){*inventory=carry_inventory;*combat=carry_combat;}
Tr2CampaignTotals tr2_campaign_totals(void){
    Tr2CampaignTotals t=prior_totals;int secrets=carry_inventory.secrets;
    t.ticks+=carry_inventory.ticks;t.distance+=carry_inventory.distance;t.kills+=carry_inventory.kills;
    t.shots+=carry_combat.shots;t.hits+=carry_combat.hits;t.medipacks+=carry_inventory.medipacks;
    t.secrets+=(secrets&1)+((secrets>>1)&1)+((secrets>>2)&1);return t;
}

static uint32_t previous_input;
int tr2_home_flare_count(void){return world.inventory?world.inventory->count[151]:0;}
int tr2_home_use_flare(void){return world.inventory?tr2_inventory_use(&world,&actor,151):0;}
const Tr2AssaultScores *tr2_home_scores(void){return &world.assault_scores;}
unsigned tr2_home_stopwatch_ticks(void){return world.inventory && session_level>0?(unsigned)world.inventory->ticks:(unsigned)world.assault_ticks;}
#ifdef TOMB_BUILD_TESTS
int tr2_home_score_test(void){return tr2_scores_test(&world.assault_scores);}
#endif
static GLuint textures[256],water_textures[256],mesh_lists,water_mesh_lists;
static Tr2Level *weapon_assets;
static GLuint weapon_textures[256],weapon_water_textures[256];
static double *mesh_radius;
Tr2Level *tr2_ring_assets(int model,unsigned *pages){
    Tr2Level *source=level;
    if(model>=157 && model<=170 && weapon_assets && !tr2_model(level,model))source=weapon_assets;
    if(pages)memcpy(pages,source==level?textures:weapon_textures,sizeof textures);
    return source;
}
Tr2Level *tr2_home_menu_assets(unsigned pages[256]){memcpy(pages,textures,sizeof textures);return level;}
static int width,height,menu_mesh_shade,object_shade;
static int health_previous,health_timer,death_ticks,death_return;
int tr2_home_dead(void){return death_ticks>0;}
int tr2_home_return_title(void){return death_return;}
void tr2_home_death_input(void){if(tr2_home_death_ready(death_ticks,1))death_return=1;}
static double eye[3],heading,pitch,accumulator;
static int world_fog,outside_visible;
static int sky_mesh;
static int object_fog_depth,object_water;
static Tr2Light object_base_light;
static double room_rectangles[1024][4];
static double fog_forward[3];
#include "../render/tr2_scene_fog.inc"
static void draw_mesh(uint32_t index);
static int sprite_index(int id);

static Tr2Water water;
static Tr2Camera camera;
static Tr2Look look;
static unsigned simulation_ticks;
static struct {int ticks,sprite;} pickup_icons[12];
static void update_pickup_icons(const Tr2Actor *source){
    for(int e=0;e<source->event_count;e++){
        if(source->event_kind[e]!=8)continue;
        for(int i=0;i<12;i++)if(!pickup_icons[i].ticks){
            pickup_icons[i].sprite=sprite_index(source->event_value[e]);
            pickup_icons[i].ticks=75;
            break;
        }
    }
    for(int i=0;i<12;i++)if(pickup_icons[i].ticks)pickup_icons[i].ticks--;
}
static int texture_phase,light_phase,camera_water;
static const Tr2Creature *model_creature;
static int water_offsets[32];
static Tr2Hair hair_state;
static int hair_wind;
static uint32_t hair_random;
typedef struct Tr2RenderEntry {
    TombRenderTrack pose,root;
    int bounds[2][6];
    int light_centre[2][3];
} Tr2RenderEntry;
static Tr2RenderEntry *render_entries,*render_entry;
static size_t render_count;
static uint64_t render_tick;
static int render_recording,render_camera_room;
static double render_alpha=1,render_view[16];
#include "../render/tr2_scene_pose.inc"
#include "../render/tr2_materials.inc"
#include "../render/tr2_masked_faces.inc"
#include "../render/tr2_room_faces.inc"
#include "../render/tr2_mesh_draw.inc"
#include "../render/tr2_model_draw.inc"
#include "../render/tr2_scene_geometry.inc"
#include "../render/tr2_scene_visibility.inc"
#include "../render/tr2_scene_draw.inc"
#include "tr2_level_session.inc"
void tr2_home_update(double seconds,uint32_t input){
    if(!level)return;
    if((input&(TR2_FORWARD|TR2_BACK))==(TR2_FORWARD|TR2_BACK))input|=TR2_ROLL;
    if((input&(TR2_LEFT|TR2_RIGHT))==(TR2_LEFT|TR2_RIGHT))input&=~(TR2_LEFT|TR2_RIGHT);
    accumulator+=seconds;
    while(accumulator>=1.0/30){
        if(death_return || world.finished || world.inventory_request){accumulator=0;break;}
        level->listener_room=camera.position.room;
        if(cutscene){
            world.hazards->light_count=0;
            cut_actor(&actor,0,NULL);
            for(uint32_t i=0;i<world.count;i++){Tr2Object *o=world.objects+i;if(o->id>=123 && o->id<=132){cut_actor(&o->pose,o->id,o);tr2_world_room(&world,(int)i,o->pose.room);}
                else if(o->active && o->id==253)tr2_emitter_tick(level,&world,o,(int)i);}
            tr2_hazards_tick(level,&world,&actor);
            tr2_world_camera(level,&world,&actor,&camera,&look);camera.position.room=(int16_t)cut_room(camera.position.x,camera.position.y,camera.position.z,camera.position.room);simulation_ticks++;render_capture(1);
            if(world.cinematic_frame+1>=(int)level->cinematic.count)world.finished=1;
            accumulator-=1.0/30;continue;
        }
        /* Count gameplay ticks only. The first frame can include a whole
           movie or load, and scripted arrivals hide the HUD caption. */
        if(level_name_ticks>0 && !world.cinematic_active)level_name_ticks--;
        unsigned finishes=world.assault_scores.total;
        uint32_t pressed=input&~previous_input;previous_input=input;
        if(!tr2_shooter.mode)input=tr2_swim_toggle(level,&actor,&water,&look,input);
        uint32_t movement=(input&~(0x80000u|32u))|(pressed&(0x80000u|32u));
        if(tr2_shooter.mode)movement=tr2_tps_input(level,&actor,movement);else movement=tr2_world_look_input(&world,&actor,&look,movement);
        actor.event_count=0;
        /* ExtraLaraControl 428830 resets the death counter before AnimateLara. */
        int hold_creature_death=actor.extra_animation && (actor.control.current==2 || actor.control.current==3) &&
            actor.control.frame<tr2_i16(level->animations.data+actor.control.animation*32+18)-30;
        if(quick_draw){movement|=TR2_DRAW_SELECTED;quick_draw=0;}
        int protected_health=tr2_invincible(level,&actor)?actor.control.health:0;
        /* ControlPhase: active items and effects precede LaraControl. */
        tr2_world_begin_tick(level,&world,&actor,movement,&look);
        /* Original controllers play these immediately. Our event queue must
           survive AnimateLara clearing its own per-animation events. */
        int early_events=actor.event_count,early_kinds[16],early_values[16];
        for(int e=0;e<early_events;e++){early_kinds[e]=actor.event_kind[e];early_values[e]=actor.event_value[e];}
        actor.event_count=0;
        int previous_water_status=actor.control.water_status;
        Tr2Actor before_move=actor;
        tr2_player_tick(level,&actor,&water,movement);
        if(tr2_tps_active(level) && !actor.control.water_status && world.vehicle<0){
            if(!(before_move.control.flags&8) && (before_move.control.current==0 || before_move.control.current==1) &&
               (actor.control.flags&8) && actor.control.current==3 && (movement&TR2_ACTION) && !actor.gun_status){
                actor.yaw=tr2_word(actor.yaw+32768);tr2_set_animation(level,&actor,95,0);actor.control.current=actor.control.goal=11;actor.speed=2;actor.move_angle=actor.yaw;tr2_shooter.drop_yaw=32768;
            }
            if(!(actor.control.flags&8) && (actor.control.animation==53 || actor.control.animation==54)){
                tr2_set_animation(level,&actor,11,0);actor.control.current=actor.control.goal=2;actor.speed=0;
            }
        }
        for(int e=0;e<early_events && actor.event_count<16;e++){int n=actor.event_count++;actor.event_kind[n]=early_kinds[e];actor.event_value[n]=early_values[e];}
        /* LaraControl 43049c calls StopSoundEffect(30) on above-water to
           underwater entry, before the splash. Do not let the scream finish. */
        if(tr2_invincible(level,&actor) || (previous_water_status==0 && actor.control.water_status==1))tr2_audio_stop_effect(30);
        tr2_world_view_tick(level,&world,&actor,movement|((tr2_tps_active(level) && tr2_shooter.aim_held)?input&TR2_ACTION:0),&look);
        if(protected_health && actor.control.health<protected_health)actor.control.health=(int16_t)protected_health;
        autosave_inventory(0);
        if(level->custom.switch_pending && !actor.extra_animation && actor.control.current!=40 && actor.control.current!=41){
            level->custom.switch_pending=0;autosave_due=1;
        }
        update_pickup_icons(&actor);
        if(health_timer>0)health_timer--;
        if(campaign_home_exit && on_home_gate_tiles(&actor))world.finished=1;
        int health=actor.control.health<0?0:actor.control.health>1000?1000:actor.control.health;
        if(health!=health_previous){health_previous=health;health_timer=40;}
        if(actor.control.health<=0){
            if(!death_ticks)tr2_audio_stop_music();
            death_ticks=hold_creature_death?1:death_ticks+1;
            death_return=tr2_home_death_ready(death_ticks,input);
        }
        if(world.assault_scores.total!=finishes)tr2_scores_save(&world.assault_scores);
        tr2_world_camera(level,&world,&actor,&camera,&look);tr2_tps_camera(level,&actor,&camera);
        if(tr2_tps_active(level)){
            world.ai_camera[0]=camera.position.x;world.ai_camera[1]=camera.position.y;world.ai_camera[2]=camera.position.z;
            memset(&look,0,sizeof look);
            if(!actor.gun_status && !actor.control.water_status && actor.control.current==2){
                int yaw=tr2_word(tr2_shooter.yaw-actor.yaw)/2,pitch=tr2_shooter.pitch/2;
                look.yaw=look.torso_yaw=(int16_t)(yaw< -8008?-8008:yaw>8008?8008:yaw);
                look.pitch=look.torso_pitch=(int16_t)(pitch< -4004?-4004:pitch>7644?7644:pitch);
            }
        }
        tr2_flip_effect_tick(&world,&actor,camera.target.y);
        tr2_audio_tick(level,&actor,&world);
        simulation_ticks++;hair_random=hair_random*0x41c64e6du+12345;light_phase=(int)((hair_random>>16)&31);render_capture(1);
        accumulator-=1.0/30;
    }
    render_alpha=fmax(0,fmin(1,accumulator*30));update_eye();tr2_audio_pump();
}
#include "../ui/tr2_level_hud.inc"
int tr2_home_at_start(void){
    if(!level || level->lara!=8 || !camera.initialized || actor.control.health<=0)return 0;
    return actor.room==16 && actor.x==19968 && actor.y==2560 && actor.z==95744 && actor.yaw==-32768;
}
#ifdef TOMB_BUILD_TESTS
#include "../../../tests/tr2/tr2_presentation_test.inc"
#endif
void tr2_home_menu_sound(int sound){if(level)tr2_audio_menu(level,sound);}
#ifdef TOMB_BUILD_TESTS
#include "../../../tests/tr2/tr2_home_test.inc"
#include "../../../tests/tr2_interpolation_render.h"
#include "../../../tests/tr2/tr2_wall_cutscene_test.inc"
#include "../../../tests/tr2/tr2_water_weapon_test.inc"
#include "../../../tests/tr2/tr2_level_test.inc"
#endif
