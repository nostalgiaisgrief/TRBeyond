/* TR3 level simulation and player dispatch.
   PC functions: above-water driver 43e800, animation dispatcher 44d2a0,
   chase target 4198fc and camera orbit 417ca3. Units are original game units. */
#include "tr3_level_runtime.h"
#include "../player/tr3_cold.h"
#include "../player/tr3_poison.h"
#include "../player/tr3_death.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "../player/tr3_actor_animation.inc"
#include "../world/tr3_home_world.h"
#include "../world/tr3_sector.h"
typedef Tr3Sector Sector;
static Sector sector_read(const Tr3Level *l,int room,int x,int z,int horizontal){
    for(unsigned hops=0;hops<l->room_count && (unsigned)room<l->room_count;hops++){
        const Tr3Room *r=l->rooms+room;
        int sx=(x-r->x)>>10,sz=(z-r->z)>>10;
        if(r->nx<3 || r->nz<3)break;
        /* GetFloor 420a9d clamps border sectors before following wall portals. */
        if(!horizontal){if((unsigned)sx>=r->nx || (unsigned)sz>=r->nz)break;}
        else if(sz<=0 || sz>=r->nz-1){
            sz=sz<=0?0:r->nz-1;if(sx<1)sx=1;if(sx>r->nx-2)sx=r->nx-2;
        }else{if(sx<0)sx=0;if(sx>=r->nx)sx=r->nx-1;}
        const uint8_t *s=r->sectors.data+(sx*r->nz+sz)*8;
        if(world_closed(l,s))return (Sector){room,-32512,-32512,255,255,0,0,0,0,-32512,-32512,0,0,0};
        int base_floor=world_block_floor(l,s,(int8_t)s[5]*256);
        int death_height=l->home_world?tr3_death_height(((HomeWorld *)l->home_world)->campaign_level):0;
        Sector decoded;
        int next=tr3_decode_sector(l,s,room,x,z,horizontal,base_floor,death_height,&decoded);
        if(next<0)return decoded;
        room=next;
    }
    return (Sector){-1,-32512,-32512,255,255,0,0,0,0,-32512,-32512,0,0,0};
}
static Sector sector(const Tr3Level *l,int room,int x,int z){return sector_read(l,room,x,z,1);}
#include "../world/tr3_actor_environment.inc"
const uint8_t *tr3_home_frame(const Tr3Home *h){
    const uint8_t *a=anim(h);
    if(!a[4] || h->frame<tr3_u16(a+16))return NULL;
    size_t off=tr3_u32(a)+(size_t)((h->frame-tr3_u16(a+16))/a[4])*a[5]*2;
    return off+18<=h->level->frames.count*2u?h->level->frames.data+off:NULL;
}
#include "../camera/tr3_camera_update.inc"
int tr3_home_init(Tr3Home *h,Tr3Level *l){
    if(l && l->home_world){HomeWorld *w=l->home_world;if(w->flipped){Tr3Home restore={.level=l};world_flip(&restore);}w->enabled=0;if(w->original_boxes)l->boxes.data=w->original_boxes;}
    if(!l || l->lara<0 || l->animations.count<=103 || !tr3_model(l,315))return 0;
    memset(h,0,sizeof *h);h->level=l;h->sprint_energy=120;
    h->air=1800;h->health=1000;h->run_jump=1;h->sound_random=h->draw_random=0xd371f947u;
    const uint8_t *p=l->items.data+24*l->lara;
    h->room=tr3_u16(p+2);h->x=tr3_i32(p+4);h->y=tr3_i32(p+8);h->z=tr3_i32(p+12);h->yaw=tr3_i16(p+16);
    set_anim(h,11,-1);h->goal=h->state;camera(h,1);return 1;
}
void tr3_home_reset_camera(Tr3Home *h){camera(h,1);}
#include "../player/tr3_ground_contact.inc"
#include "../player/tr3_home_traversal.h"
#include "../ai/tr3_home_creature.h"
#include "../ai/actors/tr3_home_monkey.h"
#include "../ai/actors/tr3_home_tiger.h"
#include "../ai/actors/tr3_home_axe.h"
#include "../ai/actors/tr3_home_croc.h"
#include "../ai/actors/tr3_home_compy.h"
#include "../ai/actors/tr3_home_raptor.h"
#include "../ai/tr3_home_raptor_emitter.h"
#include "../ai/actors/tr3_home_vulture.h"

#include "../ai/actors/tr3_home_cobra.h"
#include "../vehicles/tr3_home_quad.h"
#include "../combat/tr3_home_targeting.h"
#include "../combat/tr3_home_gun_spheres.h"
#include "../effects/tr3_home_debris.h"
#include "../ai/actors/tr3_home_shiva.h"
#include "../ai/actors/tr3_home_tony.h"
#include "../ai/actors/tr3_home_trex.h"
#include "../ai/tr3_home_creature_contact.h"
#include "../ai/actors/tr3_home_blowpipe.h"
#include "../ai/actors/tr3_home_rat.h"
#include "../ai/actors/tr3_home_dog.h"
#include "../ai/actors/tr3_home_lizard.h"
#include "../effects/tr3_home_antarctica.h"
#include "../ai/actors/tr3_home_puna.h"
#include "../vehicles/tr3_home_kayak.h"
#include "../world/tr3_home_jungle_hazards.h"
#include "../world/tr3_home_temple_traps.h"
#include "../world/tr3_home_luds_objects.h"
#include "../combat/tr3_home_guns.h"
#include "../world/tr3_home_city_objects.h"
#include "../world/tr3_home_security_laser.h"
#include "../effects/tr3_home_area51.h"
#include "../ai/actors/tr3_home_orca.h"
#include "../ai/actors/tr3_home_diver.h"
#include "../vehicles/tr3_home_upv.h"
#include "../vehicles/tr3_home_boat.h"
#include "../vehicles/tr3_home_minecart.h"
#include "../ai/actors/tr3_home_mercenary.h"
#include "../ai/actors/tr3_home_london_gunman.h"
#include "../ai/actors/tr3_home_thug.h"
#include "../ai/actors/tr3_home_baton.h"
#include "../ai/actors/tr3_home_prisoner.h"
#include "../ai/actors/tr3_home_compound_baton.h"
#include "../ai/actors/tr3_home_london_guard.h"
#include "../ai/tr3_home_mines_creatures.h"
#include "../world/tr3_home_tinnos.h"
#include "../ai/actors/tr3_home_willard.h"
#include "../ai/actors/tr3_home_compound_gunman.h"
#include "../ai/actors/tr3_home_security_gun.h"
#include "../inventory/tr3_home_pickups.h"
#include "../world/tr3_home_water_switch.h"
#include "../world/tr3_home_keys.h"
#include "../world/tr3_home_zipline.h"
#include "../world/tr3_home_blocks.h"
#include "../combat/tr3_home_flares.h"
#include "../combat/tr3_home_grenade.h"
#include "../vehicles/tr3_home_train.h"
#include "../combat/tr3_home_bullet_objects.h"
#include "../combat/tr3_home_harpoon.h"
#include "../combat/tr3_home_rocket.h"
#include "../ai/actors/tr3_home_sophia.h"
#include "../combat/tr3_home_biggun.h"
#include "../world/tr3_home_crash_objects.h"
#include "../world/tr3_home_london_objects.h"
#include "../player/tr3_jump_motion.inc"
#include "../player/tr3_home_ground.h"
#include "../player/tr3_player_update.inc"
const Tr3Bat *tr3_home_bats(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w?w->bats:NULL;}
static void world_bat_sound(void *user,const Tr3Bat *b){Tr3Home *h=user;world_sound(h,157,h->room,b->x,b->y,b->z,0);}
static void world_effects(Tr3Home *h){
    HomeWorld *inventory=h->level->home_world;
    if(inventory && inventory->enabled){
        tr3_bats_tick(inventory->bats,inventory->statistics.ticks*4,&inventory->control_random,tr3_nav_random,world_bat_sound,h);
        for(int i=inventory->effects.active.head,next;i!=-1;i=next){
            next=inventory->effects.active.next[i];
            if((inventory->effects.object[i]==366 || inventory->effects.object[i]==367))gun_shell_tick(h,i);
            else if(inventory->effects.object[i]==306)world_diver_bolt(h,i);
            else if(inventory->effects.object[i]==369)world_willard_plasma(h,i);
            else if(inventory->effects.object[i]==368)world_tinnos_bolt(h,i);
            else if(inventory->effects.object[i]==372)world_sophia_fragment(h,i);
            else if(inventory->effects.object[i]==307 && inventory->shells[i].direction==1)world_lizard_gas_tick(h,i);
            else if(inventory->effects.object[i]==307)world_mines_flame_tick(h,i);
            else if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_EFFECTS,i,tr3_home_sound_random(h));
        }
    }
}
void tr3_home_step(Tr3Home *h,unsigned keys){
    int stat_x=h->x,stat_y=h->y,stat_z=h->z;
    HomeWorld *inventory=h->level->home_world;if(inventory && inventory->enabled){keys|=inventory->inventory_keys;inventory->inventory_keys=0;}
    h->bubble_events=0;
    h->sound_count=0;
    memset(h->sound_flags,0,sizeof h->sound_flags);
    if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_BEGIN,-1,tr3_home_sound_random(h));
    world_control(h);
    world_effects(h);
    /* ControlPhase 42034b: wibble advances by four each simulation tick. */
    if(inventory && inventory->enabled)tr3_poison_tick(&h->health,&h->poison,(inventory->statistics.ticks*4)&255);
    if(h->frame_sink){
        h->frame_sink(h->sound_user,h,TR3_FRAME_BEFORE_LARA,-1,tr3_home_sound_random(h));
    }
    /* 444770 / 4446e0 / 444800: consume look directions before movement. */
    int look_horizontal=(keys&TR3_LOOK)!=0 && h->look_permitted;
    h->looking=look_horizontal;
    if(look_horizontal){
        if(keys&TR3_LEFT){keys&=~TR3_LEFT;if(h->head_yaw> -8008)h->head_yaw-=364;}
        else if(keys&TR3_RIGHT){keys&=~TR3_RIGHT;if(h->head_yaw<8008)h->head_yaw+=364;}
    }else{
        h->head_yaw=abs(h->head_yaw)<364?0:h->head_yaw-h->head_yaw/8;
        h->head_pitch=abs(h->head_pitch)<364?0:h->head_pitch-h->head_pitch/8;
    }
    int state=h->state,upv_riding=inventory && inventory->course.vehicle>=0 && inventory->items[inventory->course.vehicle].object==19;
    if(!upv_riding && (keys&TR3_LOOK) && (state==2 || state==10 || state==13 || state==56 || state==71 || state==72 || state==75 || state==80 || state==81 || state==86)){
        h->looking=1;
        if(keys&TR3_FORWARD){keys&=~TR3_FORWARD;if(h->head_pitch> -6370)h->head_pitch-=364;}
        else if(keys&TR3_BACK){keys&=~TR3_BACK;if(h->head_pitch<5460)h->head_pitch+=364;}
    }
    /* Above-water driver sets flag 8 before control; these handlers clear it
       for the following frame (sidesteps, side jumps, death and interactions). */
    h->look_permitted=1;
    if(!upv_riding)switch(h->state){case 8:case 12:case 21:case 22:case 26:case 27:case 36:case 37:case 39:case 40:case 41:case 42:case 43:case 44:case 67:h->look_permitted=0;break;}
    /* ResetLook 444800 also restores the torso with readied weapons. */
    if(h->hands_busy!=1 && world_vehicle(h)<0){h->torso_yaw=h->head_yaw;h->torso_pitch=h->head_pitch;}
    if(h->state==80 || h->state==81 || h->state==84 || h->state==85 || h->state==86)h->torso_yaw=h->torso_pitch=0;
    if(inventory && inventory->enabled)inventory->camera_defer=1;
    if(world_minecart_step(h,keys) || world_boat_step(h,keys) || world_biggun_step(h,keys) || world_quad_step(h,keys) || world_kayak_step(h,keys) || world_upv_step(h,keys)){
        if(inventory)inventory->camera_defer=0;camera(h,0);goto finish_step;
    }
    int contact_state=h->state,contact_x=h->x,contact_y=h->y,contact_z=h->z;
    move_lara(h,keys);
    world_creature_contacts(h,contact_state,contact_x,contact_y,contact_z);
    world_jungle_hazard_contacts(h,contact_state,contact_x,contact_y,contact_z);
    world_collisions(h,keys);
    world_water_switches(h,keys);
    world_pickups(h,keys);
    world_keyholes(h,keys);
    world_detonator_collision(h,contact_state,contact_x,contact_y,contact_z);
    world_zipline_mount(h,keys);
    world_blocks_collision(h,keys);
    world_boat_mount(h,keys,contact_x,contact_y,contact_z);
    world_minecart_mount(h,keys,contact_x,contact_y,contact_z);
    world_quad_mount(h,keys);
    world_kayak_collision(h,keys,contact_state,contact_x,contact_y,contact_z);
    world_biggun_mount(h,keys);
    world_upv_mount(h,keys,contact_state,contact_x,contact_y,contact_z);
    world_flares(h,keys);
    world_guns(h,keys);
    if(h->state==19){
        Sector s=actor_sector(h,h->x,h->y-381,h->z);if(s.room>=0)h->room=s.room;
    }
    h->can_climb=ladder_face(h,h->x,h->y-381,h->z);
    Sector s=actor_sector(h,h->x,h->y,h->z);
    if(s.room>=0)world_triggers(h,s.room);
    if(inventory && inventory->enabled){inventory->camera_defer=0;camera(h,0);}
finish_step:
    if(inventory && (inventory->campaign_level==16 || inventory->campaign_level==17)){int exposure=tr3_home_exposure(h);exposure=tr3_cold_step(exposure,h->water,&h->health);inventory->campaign_reserved=(inventory->campaign_reserved&0x3ffffu)|((unsigned)(exposure+2)<<18);}
    world_flood_tick(h);
    if(inventory && inventory->enabled){
        uint32_t dx=(uint32_t)(h->x-stat_x),dy=(uint32_t)(h->y-stat_y),dz=(uint32_t)(h->z-stat_z);
        inventory->statistics.distance+=(uint32_t)sqrt((double)(dx*dx+dy*dy+dz*dz));
        inventory->statistics.ticks++;
    }
}
#include "../media/tr3_home_cinematic.h"


#include "../save/tr3_home_save.h"


/* Presentation identity: fixed shots must cut rather than sweep. */
int tr3_home_camera_shot(const Tr3Home *h){
 const HomeWorld *w=h->level?h->level->home_world:NULL;return w && w->fixed_active?w->fixed_index+1:0;
}
