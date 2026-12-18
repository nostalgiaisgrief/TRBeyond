/* Owned PC executable: SwitchCollision 45c170, SwitchControl 45cc60,
   SwitchTrigger 45ccb0, TriggerActive 421d80, DoorControl 459260.
   Sector overlays retain the original loaded bytes for reference probes. */
#include "tr3_course.h"
#include "../combat/tr3_target.h"
#include "../ai/tr3_creature_mood.h"
#include "../ai/actors/tr3_winston.h"
#include "../vehicles/tr3_quad.h"
#include "../combat/tr3_pistols.h"
#include "../combat/tr3_flare.h"
#include "tr3_active_list.h"
#include "../effects/tr3_effect_slots.h"
#include "../ai/actors/tr3_fish.h"
#include "../runtime/tr3_campaign_start.h"
#include "tr3_flip.h"
#include "../audio/tr3_music.h"
#include "../combat/tr3_ammo.h"
#include "../ai/actors/tr3_tony.h"
#include "../ai/actors/tr3_sophia_state.h"
#include "../ai/actors/tr3_puna.h"

#define HOME_CREATURES 64
typedef struct {Tr3Lot lot;Tr3NavNode *nodes;int index,enabled,mood,max_turn,flags,target[3];int enemy,carried,ai,hurt,alerted,reached,patrol,head;} HomeCreature;
static void world_monkey_control(Tr3Home *h,int index);
static void world_luds_pulse(Tr3Home *h,Tr3HomeItem *p);
static void world_luds_pendulum(Tr3Home *h,Tr3HomeItem *p);
static void world_city_box(Tr3Home *h,Tr3HomeItem *p);
static void world_city_fence(Tr3Home *h,Tr3HomeItem *p);
static void world_temple_trap(Tr3Home *h,Tr3HomeItem *p);
static void world_dart_control(Tr3Home *h,Tr3HomeItem *p);
static void world_shiva_control(Tr3Home *h,int index);
static void world_cobra_control(Tr3Home *h,int index);
static void world_tiger_control(Tr3Home *h,int index);
static void world_axe_control(Tr3Home *h,int index);
static void world_blowpipe_control(Tr3Home *h,int index);
static void world_boat_tick(Tr3Home *h,Tr3HomeItem *p,unsigned keys,int ridden);
static void world_upv_control(Tr3Home *h,int index);
static void world_diver_control(Tr3Home *h,int index);
static void world_croc_control(Tr3Home *h,int index);
static void world_antarctica_emitter(Tr3Home *h,Tr3HomeItem *p);
static void world_mines_ranged(Tr3Home *h,int index);
static void world_mines_brute(Tr3Home *h,int index);
static void world_willard(Tr3Home *h,int index);
static void world_tinnos_wasp(Tr3Home *h,int index);
static void world_tinnos_warrior(Tr3Home *h,int index);
static void world_tinnos_nest(Tr3Home *h,Tr3HomeItem *p);
static void world_tinnos_dragon(Tr3Home *h,Tr3HomeItem *p);
static void world_lizard_control(Tr3Home *h,int index);
static void world_compy_control(Tr3Home *h,int index);
static void world_raptor_control(Tr3Home *h,int index);
static void world_london_gunman_control(Tr3Home *h,int index);
static void world_london_guard_control(Tr3Home *h,int index);
static void world_london_beacon(Tr3Home *h,Tr3HomeItem *p);
static void world_cleaner_control(Tr3Home *h,int index);
static int cleaner_blocked(Tr3Home *h,const uint8_t *s);
static void world_flood_tick(Tr3Home *h);
static void world_train_control(Tr3Home *h,Tr3HomeItem *p);
static void world_train_hit(Tr3Home *h,Tr3HomeItem *p);
static void world_breakable_control(Tr3Home *h,Tr3HomeItem *p);
static void world_mercenary_control(Tr3Home *h,int index);
static void world_trex_control(Tr3Home *h,int index);
static void world_raptor_emitter(Tr3Home *h,Tr3HomeItem *p);
static void world_carcass_control(Tr3Home *h,Tr3HomeItem *p);
static void world_earthquake_control(Tr3Home *h,Tr3HomeItem *p);
static void world_puna_shield_hit(Tr3Home *h,Tr3HomeItem *p,const int point[3]);
static void world_puna_control(Tr3Home *h,int index);
static void world_tony_control(Tr3Home *h,int index);
static void world_compound_baton_control(Tr3Home *h,int index);
static void world_compound_gunman_control(Tr3Home *h,int index);
static void world_security_laser_control(Tr3Home *h,Tr3HomeItem *p);
static void world_orca_control(Tr3Home *h,int index);
static void world_area51_missile(Tr3Home *h,Tr3HomeItem *p);
static void world_area51_laser_init(Tr3HomeItem *p);
static void world_area51_laser(Tr3Home *h,Tr3HomeItem *p);
static void world_area51_pulse(Tr3Home *h,Tr3HomeItem *p);
static void world_security_gun(Tr3Home *h,int index);
static void world_prisoner_control(Tr3Home *h,int index);
static void world_baton_control(Tr3Home *h,int index);
static void world_sophia_control(Tr3Home *h,int index);
static void world_sophia_bolt(Tr3Home *h,Tr3HomeItem *p);
static void world_thug_control(Tr3Home *h,int index);
static void world_dog_control(Tr3Home *h,int index);
static void world_rat_control(Tr3Home *h,int index);
static void world_vulture_control(Tr3Home *h,int index);
static void world_activate_enemy(Tr3Home *h,Tr3HomeItem *p);
static void world_fish_control(Tr3Home *h,Tr3HomeItem *p);
static void world_crystal(Tr3Home *h,Tr3HomeItem *p);
static void world_spike_wall(Tr3Home *h,Tr3HomeItem *p);
static void world_rolling_ball(Tr3Home *h,Tr3HomeItem *p);
static inline void world_creatures(Tr3Home *h);
static void world_creature_control(Tr3Home *h,int i);
static void world_zipline_control(Tr3Home *h,Tr3HomeItem *p);
static void world_blocks_init(Tr3Home *h);
static void world_flip(Tr3Home *h);
static void world_block_floor_set(Tr3Home *h,Tr3HomeItem *p,int present);
static void world_block_control(Tr3Home *h,Tr3HomeItem *p);
static void world_flare_control(Tr3Home *h,Tr3HomeItem *p);
static void world_grenade_control(Tr3Home *h,Tr3HomeItem *p);
static void world_rocket_control(Tr3Home *h,Tr3HomeItem *p);
static void grenade_fire(Tr3Home *h);
static void harpoon_fire(Tr3Home *h);
static void world_harpoon_control(Tr3Home *h,Tr3HomeItem *p);
typedef struct {Tr3Statistics statistics;int hit_direction,hit_frame,hit_duck;int enabled,completed,flipped,current_sink,current_velocity[2];unsigned flip_flags[1024],secrets;int camera_pose[5];int camera_bounce,camera_perspective;int camera_defer,fixed_active,fixed_index,fixed_last,fixed_timer,fixed_target,fixed_was,fixed_return;uint16_t fixed_flags[1024];unsigned count;const uint8_t *original_boxes;Tr3Music music;int campaign_level;int pad_latched,targets_reset;Tr3Course course;HomeCreature creatures[HOME_CREATURES];int lot_slots[5],nonlot_slots[12];int item_ai[TR3_ACTIVE_CAPACITY];uint32_t control_random,draw_random;Tr3Quad quad;Tr3QuadInput quad_input;int quad_index,quad_exhaust;Tr3Pistols pistols;int gun_type,gun_request,rifle_live,rifle_mesh;Tr3HomeItem rifle;Tr3Arsenal arsenal;Tr3GunShell shells[TR3_EFFECT_COUNT];uint8_t shell_alive[TR3_EFFECT_COUNT];Tr3Flare flare;int flare_count,flare_light_count,flare_lights[32][7];int inventory[8],inventory_choice,inventory_request,inventory_keys,inventory_denial[3];int pistols_owned,small_medipacks,large_medipacks,save_crystals,pistol_ammo,gun_smoke[2],gun_light[7],impact_count;Tr3Spark impacts[32];int audio_count;Tr3HomeSound audio[32];Tr3HomeSoundSink sound_sink;void *sound_user;Tr3ActiveList active;Tr3EffectSlots effects;Tr3FishSchool fish;int fish_cooldown,shiva_effect_joint,shiva_lara_extra;Tr3Tony tony;unsigned campaign_regions,campaign_reserved;union {struct {uint8_t laser_colours[32];int security_barrel,missile_launched;};Tr3KayakWakes kayak_wakes;Tr3UpvWakes upv_wakes;Tr3SophiaState sophia;};Tr3Bat bats[32];int kayak_scrape,flood_timer;Tr3Puna puna;Tr3Statistics history[32];Tr3HomeItem items[];} HomeWorld;
void tr3_home_start_jungle(Tr3Home *h){
 HomeWorld *w=h->level->home_world;if(!w || !w->enabled)return;
 w->campaign_level=1;w->music.ambient=34;w->music.ambient_playing=1;
 unsigned char start[51];tr3_jungle_start_info(start);
 w->pistols_owned=(start[23]&2)!=0;w->pistol_ammo=tr3_u16(start);
 w->small_medipacks=start[16];w->large_medipacks=start[17];w->flare_count=start[19];w->save_crystals=start[20];
}
void tr3_home_set_perspective(Tr3Home *h,int perspective){HomeWorld *w=h->level->home_world;if(w)w->camera_perspective=perspective;}
int tr3_home_completed(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w && w->enabled && w->completed;}
unsigned tr3_home_regions(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w?w->campaign_regions:0;}
void tr3_home_set_regions(Tr3Home *h,unsigned flags){HomeWorld *w=h->level->home_world;if(w)w->campaign_regions=flags;}
void tr3_home_set_start_music(Tr3Home *h,int track){HomeWorld *w=h->level->home_world;if(w){w->music.ambient=track;w->music.ambient_playing=track!=0;}}
void tr3_home_statistics(const Tr3Home *h,Tr3Statistics *out){HomeWorld *w=h->level->home_world;memset(out,0,sizeof *out);if(w){*out=w->statistics;out->secrets=(uint8_t)w->secrets;}}
int tr3_home_hit_pose(const Tr3Home *h,int *animation,int *frame){
 HomeWorld *w=h->level->home_world;if(!w || !w->enabled || w->hit_direction<0)return 0;
 static const int standing[]={125,127,126,128},crouched[]={294,295,293,296};
 int duck=w->hit_duck; /* Lara flag 0x400, distinct from low-ceiling flag 0x20. */
 int id=(duck?crouched:standing)[w->hit_direction&3];if((unsigned)id>=h->level->animations.count)return 0;
 const uint8_t *a=h->level->animations.data+32*id;*animation=id;*frame=tr3_i16(a+16)+w->hit_frame*a[4];return 1;
}
void tr3_home_carry(const Tr3Home *h,Tr3Carry *out){
 HomeWorld *w=h->level->home_world;memset(out,0,sizeof *out);if(!w)return;
 memcpy(out->history,w->history,sizeof out->history);if((unsigned)w->campaign_level<32)out->history[w->campaign_level]=w->statistics;
 out->pistols=w->pistols_owned;out->gun=w->gun_type?w->gun_type:1;out->small=(uint8_t)w->small_medipacks;out->large=(uint8_t)w->large_medipacks;out->flares=(uint8_t)w->flare_count;out->crystals=(uint8_t)w->save_crystals;
 for(int i=0;i<7;i++){out->owned[i]=w->arsenal.owned[i];out->ammo[i]=(uint16_t)w->arsenal.ammo[i];out->boxes[i]=w->arsenal.boxes[i];}
}
void tr3_home_restore_carry(Tr3Home *h,const Tr3Carry *in,int campaign){
 HomeWorld *w=h->level->home_world;if(!w)return;
 memcpy(w->history,in->history,sizeof w->history);w->campaign_level=campaign;w->music.ambient=34;w->music.ambient_playing=1;
 w->pistols_owned=in->pistols;w->pistol_ammo=1000;w->gun_type=in->gun;
 w->small_medipacks=in->small;w->large_medipacks=in->large;w->flare_count=in->flares;w->save_crystals=in->crystals;
 for(int i=0;i<7;i++){w->arsenal.owned[i]=in->owned[i];w->arsenal.ammo[i]=in->ammo[i];w->arsenal.boxes[i]=in->boxes[i];}
 for(unsigned i=0;i<w->count;i++){Tr3HomeItem *p=w->items+i;if(p->object>=161 && p->object<=167 && in->owned[p->object-161])p->object+=8;}
}
static int world_vehicle(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w && w->enabled?w->course.vehicle:-1;}
uint32_t *tr3_home_sound_random(Tr3Home *h){HomeWorld *w=h->level->home_world;return w && w->enabled?&w->control_random:&h->sound_random;}
uint32_t *tr3_home_draw_random(Tr3Home *h){HomeWorld *w=h->level->home_world;return w && w->enabled?&w->draw_random:&h->draw_random;}
void tr3_home_set_sound_sink(Tr3Home *h,Tr3HomeSoundSink sink,void *user){
    h->sound_sink=sink;h->sound_user=user;HomeWorld *w=h->level->home_world;
    if(w){w->sound_sink=sink;w->sound_user=user;}
}
static void world_audio_event(HomeWorld *w,Tr3HomeSound event){
    if(w->sound_sink)w->sound_sink(w->sound_user,&event,&w->control_random);
    if(w->audio_count<32)w->audio[w->audio_count++]=event;
}
static void world_sound(Tr3Home *h,int id,int room,int x,int y,int z,unsigned flags){world_audio_event(h->level->home_world,(Tr3HomeSound){id,room,x,y,z,flags});}
/* Negative event IDs encode StopSoundEffect, without consuming sound RNG. */
static void world_sound_stop(Tr3Home *h,int id){world_sound(h,-id-1,-1,0,0,0,0);}
int tr3_home_world_sounds(const Tr3Home *h,const Tr3HomeSound **out){HomeWorld *w=h->level->home_world;*out=w?w->audio:NULL;return w && w->enabled?w->audio_count:0;}
/* Initial room lists are populated by head insertion. ItemNewRoom inserts
   moved items at the head too; retain that order for CreatureCreature. */
static void world_link_room(HomeWorld *w,Tr3HomeItem *p){
    if(p->linked_room==p->room)return;
    unsigned last=0;for(unsigned i=0;i<w->count;i++)if(w->items[i].room_order>last)last=w->items[i].room_order;
    p->room_order=last+1;p->linked_room=p->room;
}
static void world_activate(HomeWorld *w,Tr3HomeItem *p){
    if(p->active && w->active.linked[p-w->items])return;
    unsigned last=0;for(unsigned i=0;i<w->count;i++)if(w->items[i].active_order>last)last=w->items[i].active_order;
    p->active_order=last+1;p->active=p->status=1;tr3_active_add(&w->active,(int)(p-w->items));
}
static void world_deactivate(HomeWorld *w,Tr3HomeItem *p){p->active=0;tr3_active_remove(&w->active,(int)(p-w->items));}
int tr3_home_course(const Tr3Home *h,Tr3CourseSnapshot *out){HomeWorld *w=h->level->home_world;if(!w || !w->enabled)return 0;memcpy(out,&w->course,sizeof *out);return 1;}
void tr3_home_set_records(Tr3Home *h,const unsigned records[2][10]){HomeWorld *w=h->level->home_world;if(w && w->enabled)memcpy(w->course.records,records,sizeof w->course.records);}
static int world_switch(int object){return object==117 || object==118 || object==128 || object==129 || object==130;}
static int world_door(int object){return object>=131 && object<=138;}
const Tr3HomeItem *tr3_home_item(const Tr3Home *h,unsigned index){
    HomeWorld *w=h->level->home_world;
    return w && w->enabled && index<w->count?w->items+index:NULL;
}
static const uint8_t *world_sector(const Tr3Level *l,int room,int x,int z){
    if((unsigned)room>=l->room_count)return NULL;
    const Tr3Room *r=l->rooms+room;
    int sx=(x-r->x)>>10,sz=(z-r->z)>>10;
    return (unsigned)sx<r->nx && (unsigned)sz<r->nz?r->sectors.data+8*(sx*r->nz+sz):NULL;
}
static int world_portal(const Tr3Level *l,const uint8_t *s){
    if(!s)return -1;
    unsigned pos=tr3_u16(s);
    /* GetDoor 4222b0 skips a floor and ceiling tilt before the portal. */
    for(int i=0;i<3 && pos && pos+1<l->floors.count;i++){
        unsigned cmd=tr3_u16(l->floors.data+2*pos);
        if((cmd&31)==1)return tr3_u16(l->floors.data+2*(pos+1));
        if((cmd&32768) || ((cmd&31)!=2 && (cmd&31)!=3))break;
        pos+=2;
    }
    return -1;
}
/* InitialiseDoor 458e50 chooses the box beyond a wall portal, at the same
   coordinates as its saved sector. ShutThatDoor/OpenThatDoor 458dc0/458e10
   toggle the blockable box's 0x4000 bit as well as closing/opening geometry. */
static int world_door_box(const Tr3Level *l,const Tr3HomeItem *p,int side){
    const uint8_t *s=p->door_sectors[side];if(!s)return 2047;
    int next=world_portal(l,s);
    if((unsigned)next<l->room_count){
        int dx=side<2?(p->yaw==16384?-1024:p->yaw==-16384?1024:0):0;
        int dz=side<2?(p->yaw==0?-1024:p->yaw==-32768?1024:0):0;
        s=world_sector(l,next,p->x+dx,p->z+dz);if(!s)return 2047;
    }
    unsigned box=(tr3_u16(s+2)>>4)&2047;
    return box<l->boxes.count && (tr3_u16(l->boxes.data+8*box+6)&0x8000)?(int)box:2047;
}
static void world_door_open(Tr3Level *l,Tr3HomeItem *p,int open){
    for(int side=0;side<4;side++){
        int box=world_door_box(l,p,side);if(box==2047)continue;
        uint8_t *flags=(uint8_t *)l->boxes.data+8*box+6;
        unsigned value=tr3_u16(flags);value=open?value&~0x4000u:value|0x4000u;
        flags[0]=(uint8_t)value;flags[1]=(uint8_t)(value>>8);
    }
    p->open=open;
}
/* Owned loader 481a4f initializes 256 item slots. */
static unsigned world_capacity(const Tr3Level *l){return l->items.count<256?256:l->items.count;}
int tr3_home_enable_world(Tr3Home *h){
    Tr3Level *l=h->level;
    if(world_capacity(l)>TR3_ACTIVE_CAPACITY)return 0;
    if(!l->home_world)l->home_world=calloc(1,sizeof(HomeWorld)+world_capacity(l)*sizeof(Tr3HomeItem)+HOME_CREATURES*(l->boxes.count+1)*sizeof(Tr3NavNode)+l->boxes.count*8);
    HomeWorld *w=l->home_world;if(!w)return 0;
    if(w->flipped)world_flip(h);
    const uint8_t *original_boxes=w->original_boxes?w->original_boxes:l->boxes.data;
    memset(w,0,sizeof(HomeWorld)+world_capacity(l)*sizeof(Tr3HomeItem));w->original_boxes=original_boxes;
    uint8_t *boxes=(uint8_t *)((Tr3NavNode *)(w->items+world_capacity(l))+HOME_CREATURES*(l->boxes.count+1));memcpy(boxes,original_boxes,l->boxes.count*8);l->boxes.data=boxes;w->count=l->items.count;w->enabled=1;
    w->control_random=w->draw_random=0xd371f947u;tr3_active_init(&w->active);tr3_effect_slots_init(&w->effects);
    w->sound_sink=h->sound_sink;w->sound_user=h->sound_user;
    for(int i=0;i<HOME_CREATURES;i++){w->creatures[i].index=-1;w->creatures[i].enemy=-1;w->creatures[i].carried=-1;w->creatures[i].nodes=(Tr3NavNode *)(w->items+world_capacity(l))+i*(l->boxes.count+1);}
    w->course.vehicle=w->quad_index=-1;w->hit_direction=-1;
    w->pistols.target=-1;w->inventory_choice=-1;w->fixed_index=w->fixed_last=w->fixed_target=-1;
    for(unsigned i=0;i<l->cameras.count && i<1024;i++)w->fixed_flags[i]=tr3_u16(l->cameras.data+16*i+14);
    for(unsigned i=0;i<w->count;i++){
        Tr3HomeItem *p=w->items+i;const uint8_t *raw=l->items.data+24*i;
        p->object=tr3_u16(raw);p->room=tr3_u16(raw+2);p->x=tr3_i32(raw+4);p->y=tr3_i32(raw+8);p->z=tr3_i32(raw+12);p->yaw=tr3_i16(raw+16);
        p->linked_room=p->room;p->room_order=p->active_order=i+1;
        p->flags=tr3_u16(raw+22);p->other_room=-1;
        const uint8_t *m=tr3_model(l,(unsigned)p->object);
        p->animation=m?tr3_u16(m+16):0;
        if((unsigned)p->animation>=l->animations.count)p->animation=0;
        const uint8_t *a=l->animations.data+32*p->animation;
        p->frame=tr3_u16(a+16);p->state=p->goal=tr3_u16(a+6);
        if(p->object>=66 && p->object<=68)p->health=-16384;
        if(p->object==64){p->health=100;p->animation++;p->frame=tr3_i16(l->animations.data+32*p->animation+16);p->state=p->goal=1;p->open=5;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==30)p->health=8;
        if(p->object==291)world_area51_laser_init(p);
        if(p->object==60 || p->object==62 || p->object==65){p->health=p->object==60?25:p->object==62?20:15;p->animation+=6;p->frame=tr3_i16(l->animations.data+32*p->animation+16);p->state=p->goal=1;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==57){p->health=300;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==373)p->health=-16384;
        if(p->object==48)p->item_flags[0]=((int)i&3)*96;
        if(p->object==19){p->open=2;p->other_room=0x555056;}
        if(p->object==18){p->item_flags[0]=30;p->item_flags[2]=p->yaw;}
        if(p->object==71){
            p->yaw=(int16_t)(p->yaw+((tr3_nav_random(&w->control_random)-16384)>>1));p->health=8;p->animation+=2;p->frame=tr3_i16(l->animations.data+32*p->animation+16);p->state=p->goal=6;p->status=3;
            for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}
        }
        if(p->object==40 || p->object==37 || (p->object==51 || p->object==63)){if(p->object!=63)p->yaw=(int16_t)(p->yaw+((tr3_nav_random(&w->control_random)-16384)>>1));p->health=(p->object==51 || p->object==63)?45:30;p->animation+=12;p->frame=tr3_i16(l->animations.data+32*p->animation+16);p->state=p->goal=1;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if((p->object==56 || p->object==39) || p->object==61){p->health=p->object==39?34:28;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==58){p->x=(p->x&~511)|512;p->z=(p->z&~511)|512;p->health=-16384;p->item_flags[0]=1024;p->item_flags[2]=64;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==287){p->health=800;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==288){p->health=90;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==49 || p->object==44 || p->object==45 || p->object==46 || p->object==42 || p->object==50){p->health=p->object==49?200:p->object==44?24:p->object==45?130:p->object==46?90:p->object==42?50:36;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==35){p->health=36;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==34){p->yaw=(int16_t)(p->yaw+((tr3_nav_random(&w->control_random)-16384)>>1));p->health=10;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==20 || p->object==21 || p->object==25 || p->object==32 || p->object==26){p->health=p->object==25?-16384:p->object==26?20:p->object==32?42:28;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==28){p->health=24;p->status=3;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==53){p->yaw=(int16_t)(p->yaw+((tr3_nav_random(&w->control_random)-16384)>>1));p->health=20;p->animation+=6;p->frame=tr3_i16(l->animations.data+32*p->animation+16);p->state=p->goal=1;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if((p->object==22 || p->object==41)){p->health=16;p->animation+=8;p->frame=tr3_i16(l->animations.data+32*p->animation+16);p->state=p->goal=1;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==23){p->health=4;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==27 || p->object==29){p->yaw=(int16_t)(p->yaw+((tr3_nav_random(&w->control_random)-16384)>>1));p->health=p->object==27?8:18;p->status=3;p->animation+=p->object==27?14:5;p->frame=tr3_i16(l->animations.data+32*p->animation+16);p->state=p->goal=p->object==27?7:2;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==73 || p->object==36){const int rad[]={200,400,500,500,475},height[]={-1536,-1280,-832,-384,0};for(int row=0;row<5;row++)for(int j=0;j<8;j++){Tr3TonyShield *v=w->tony.shield+8*row+j;v->x=(int16_t)(tr3_visual_trig[j*1024]*rad[row]>>11);v->y=height[row];v->z=(int16_t)(tr3_visual_trig[j*1024+1]*rad[row]>>11);}p->health=200;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==70){p->health=100;p->animation+=14;p->frame=tr3_i16(l->animations.data+32*p->animation+16);p->state=p->goal=4;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==69){p->yaw=(int16_t)(p->yaw+((tr3_nav_random(&w->control_random)-16384)>>1));p->health=-16384;p->item_flags[2]=8;p->animation+=2;p->frame=tr3_i16(l->animations.data+32*p->animation+16)+45;p->state=p->goal=3;p->status=3;for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index<0){w->creatures[n].index=(int)i;break;}}
        if(p->object==108){p->animation+=3;p->frame=tr3_i16(l->animations.data+32*p->animation+16);p->state=1;}
        if(p->object==101){const uint8_t *s=world_sector(l,p->room,p->x,p->z);unsigned box=s?(tr3_u16(s+2)>>4)&2047:2047;if(box<l->boxes.count && (tr3_u16(l->boxes.data+8*box+6)&0x8000))((uint8_t *)l->boxes.data)[8*box+7]|=0x40;}
        if(p->object==111){p->animation+=2;p->frame=tr3_i16(l->animations.data+32*p->animation+16);p->state=1;}
        if(p->object==16){w->quad_index=(int)i;w->quad.momentum_yaw=(int16_t)p->yaw;}
        if(p->object==49){p->open=p->other_room=-1;p->item_flags[0]=p->item_flags[2]=1;}
        if(p->object==44){p->animation=tr3_u16(tr3_model(l,44)+16)+2;p->frame=tr3_i16(l->animations.data+32*p->animation+16);p->state=p->goal=2;p->age=tr3_nav_random(&w->control_random)&127;}
        if(p->object==47){p->health=150;p->visual_active=0x54494e4e;}
        if(p->object==282){p->visual_active=0x54494e4e;p->health=-16384;p->animation=tr3_u16(tr3_model(l,282)+16)+1;p->frame=tr3_i16(l->animations.data+32*p->animation+16);p->state=p->goal=1;}
        if(p->object==17){p->health=p->box=0;p->visual_active=0x43415254;}
        if(p->object==360 || p->object==361){p->health=20;w->creatures[p->object-360].index=(int)i;}
        if(p->flags&0x100){p->status=3;p->flags&=~0x100;}
        if((p->flags&0x3e00)==0x3e00){p->flags=(p->flags&~0x3e00)|0x4000;world_activate(w,p);}
        if(world_door(p->object)){
            int dx=p->yaw==16384?-1024:p->yaw==-16384?1024:0;
            int dz=p->yaw==0?-1024:p->yaw==-32768?1024:0;
            p->door_sectors[0]=world_sector(l,p->room,p->x+dx,p->z+dz);
            int alt=l->rooms[p->room].alternate;
            p->door_sectors[1]=world_sector(l,alt,p->x+dx,p->z+dz);
            int next=world_portal(l,p->door_sectors[0]);p->other_room=next;
            if((unsigned)next<l->room_count){
                p->door_sectors[2]=world_sector(l,next,p->x,p->z);
                p->door_sectors[3]=world_sector(l,l->rooms[next].alternate,p->x,p->z);
            }
            world_door_open(l,p,0);
        }
    }
    for(unsigned i=0;i<w->count;i++){Tr3HomeItem *p=w->items+i;if(p->object==180 && p->status!=3)world_activate(w,p);if(p->object==88 || p->object==89){const uint8_t *s=world_sector(l,p->room,p->x,p->z);if(s)p->floor=(int8_t)s[5]*256;}}
    world_blocks_init(h);
    /* GetAIObjects 466590: markers on an intelligent item's X/Z in the
       same room supply AI bits and route identifier, then leave the room. */
    for(int n=2;n<HOME_CREATURES;n++)if(w->creatures[n].index>=0){
        HomeCreature *c=w->creatures+n;Tr3HomeItem *p=w->items+c->index;c->ai=0;
        for(unsigned j=w->count;j-->0;){Tr3HomeItem *q=w->items+j;
            if(q->object<74 || q->object>=79 || q->room!=p->room || q->x!=p->x || q->z!=p->z)continue;
            c->ai|=1<<(q->object-74);p->item_flags[3]=q->yaw;q->status=3;q->room=255;world_deactivate(w,q);
        }
    }
    for(int n=2;n<HOME_CREATURES;n++){HomeCreature *c=w->creatures+n;if(c->index<0 || (w->items[c->index].object!=39 && w->items[c->index].object!=63 && w->items[c->index].object!=60 && w->items[c->index].object!=61 && w->items[c->index].object!=70 && w->items[c->index].object!=73 && w->items[c->index].object!=36 && w->items[c->index].object!=57))continue;Tr3HomeItem *p=w->items+c->index;
        for(unsigned j=0;j<w->count;j++){Tr3HomeItem *q=w->items+j;if(((p->object==39 && q->object>=160 && q->object<=179) || q->object==205 || q->object==206 || q->object==207 || q->object==208 || q->object==224 || q->object==240 || q->object==242 || q->object==243) && q->room==p->room && q->x==p->x && q->z==p->z){c->carried=(int)j;q->room=255;world_link_room(w,q);}}}
    w->puna.lizard_index=-1;for(unsigned i=0;i<w->count;i++)if(w->items[i].object==36)for(unsigned j=0;j<w->count;j++)if(w->items[j].object==35 && w->items[j].room==w->items[i].room){w->puna.lizard_index=(int)j;w->puna.lizard_room=w->items[j].room;break;}
    for(unsigned i=0;i<w->count;i++)if(w->items[i].object>=66 && w->items[i].object<=68)world_security_laser_control(h,w->items+i);
    return 1;
}
static int world_block_floor(const Tr3Level *l,const uint8_t *s,int floor){
    HomeWorld *w=l->home_world;if(!w || !w->enabled)return floor;
    for(unsigned i=0;i<w->count;i++){
        const Tr3HomeItem *p=w->items+i;
        if(p->object>=97 && p->object<=100 && p->door_sectors[0]==s)floor=p->floor;
    }
    return floor;
}
static int world_closed(const Tr3Level *l,const uint8_t *s){
    HomeWorld *w=l->home_world;if(!w || !w->enabled)return 0;
    for(unsigned i=0;i<w->count;i++){
        Tr3HomeItem *p=w->items+i;
        if(world_door(p->object) && !p->open)for(int j=0;j<4;j++)if(p->door_sectors[j]==s)return 1;
    }
    return 0;
}
static int world_active(Tr3HomeItem *p){
    int result=!(p->flags&0x4000);
    if((p->flags&0x3e00)!=0x3e00 || p->timer==-1)return !result;
    if(p->timer && !--p->timer)p->timer=-1;
    return result;
}
/* Trapdoor footprint and height callbacks, owned EXE 46e590..46e6e1.
   The outdoor monkey bars are six closed object-139 trapdoors. Their
   underside is 256 units below the top, and each spans two sectors. */
static int world_trapdoor_contains(const Tr3HomeItem *p,int x,int z){
    int dx=(x>>10)-(p->x>>10),dz=(z>>10)-(p->z>>10);
    return (p->yaw==0 && !dx && (dz==0 || dz==1)) ||
        (p->yaw==-32768 && !dx && (dz==0 || dz==-1)) ||
        (p->yaw==16384 && !dz && (dx==0 || dx==1)) ||
        (p->yaw==-16384 && !dz && (dx==0 || dx==-1));
}
static void world_object_heights(const Tr3Home *h,int room,int x,int y,int z,int *floor,int *ceiling,int *type,int *support){
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled)return;
    const Tr3Level *l=h->level;const uint8_t *s=world_sector(l,room,x,z);if(!s)return;
    unsigned at=tr3_u16(s);
    /* GetHeight/GetCeiling dispatch the object references in floor data,
       irrespective of whether their gameplay trigger is currently active. */
    while(at && at<l->floors.count){
        unsigned cmd=tr3_u16(l->floors.data+2*at++),kind=cmd&31;
        if(kind==4){
            at++; /* Trigger flags, not an object reference. */
            while(at<l->floors.count){
                unsigned action=tr3_u16(l->floors.data+2*at++),op=(action>>10)&15,index=action&1023;
                if(op==0 && index<w->count){
                    const Tr3HomeItem *p=w->items+index;
                    if(p->object==83 && (p->state==0 || p->state==1)){int top=p->y-512;if(y<=top){*floor=top;*type=1;if(support)*support=1;}else *ceiling=top+256;}
                    /* BridgeFlat/Tilt1/Tilt2 height callbacks 4597e0..4599bf.
                       Floor-data references define the footprint, not the mesh. */
                    if(p->object>=142 && p->object<=144){
                        int offset=(p->yaw==0?-x:p->yaw==-32768?x:p->yaw==16384?z:-z)&1023;
                        int height=p->y+(p->object==142?0:offset>>(p->object==143?2:1));
                        if(y<=height){*floor=height;*type=0;if(support)*support=1;}else *ceiling=height+256;
                    }
                    if((p->object==139 || p->object==140) && !p->state && world_trapdoor_contains(p,x,z)){
                        if(y<=p->y && p->y<*floor){*floor=p->y;*type=0;if(support)*support=1;}
                        if(y>p->y && p->y>*ceiling)*ceiling=p->y+256;
                    }
                }
                if(op==1 && at<l->floors.count)action=tr3_u16(l->floors.data+2*at++);
                if(action&32768)break;
            }
        }else if(kind==1 || kind==2 || kind==3 || (kind>=7 && kind<=18))at++;
        if(cmd&32768)break;
    }
}
static void world_animate(const Tr3Level *l,Tr3HomeItem *p){
    p->hit=p->touch=0;
    const uint8_t *a=l->animations.data+32*p->animation;p->frame++;
    unsigned first=tr3_u16(a+26),count=tr3_u16(a+24);
    for(unsigned i=0;p->state!=p->goal && i<count && first+i<l->changes.count;i++){
        const uint8_t *c=l->changes.data+6*(first+i);
        if(tr3_u16(c)!=p->goal)continue;
        unsigned base=tr3_u16(c+4),n=tr3_u16(c+2);
        for(unsigned j=0;j<n && base+j<l->ranges.count;j++){
            const uint8_t *r=l->ranges.data+8*(base+j);
            if(p->frame<tr3_i16(r) || p->frame>tr3_i16(r+2))continue;
            p->animation=tr3_u16(r+4);p->frame=tr3_u16(r+6);
            a=l->animations.data+32*p->animation;p->state=tr3_u16(a+6);if(p->required==p->state)p->required=0;i=count;break;
        }
    }
    if(p->frame>tr3_u16(a+18)){
        unsigned at=tr3_u16(a+30);
        static const unsigned args[]={0,3,2,0,0,2,2};
        for(unsigned i=0;i<tr3_u16(a+28) && at<l->commands.count;i++){
            unsigned op=tr3_u16(l->commands.data+2*at++);if(op>6)break;
            if(op==4){p->status=2;HomeWorld *w=l->home_world;
                if(w)for(int c=0;c<HOME_CREATURES;c++)if(w->creatures[c].index>=0 && w->items+w->creatures[c].index==p){p->after_death=1;break;}
            }
            if(op==1){const uint8_t *v=l->commands.data+2*at;int x=tr3_i16(v),z=tr3_i16(v+4);p->x+=(x*sine(p->yaw+16384)+z*sine(p->yaw))>>14;p->y+=tr3_i16(v+2);p->z+=(z*sine(p->yaw+16384)-x*sine(p->yaw))>>14;}
            if(op==2){p->fall=tr3_i16(l->commands.data+2*at);p->speed=tr3_i16(l->commands.data+2*at+2);p->gravity=1;}
            at+=args[op];
        }
        p->animation=tr3_u16(a+20);p->frame=tr3_u16(a+22);
        int state=tr3_u16(l->animations.data+32*p->animation+6);
        if(state!=p->state)p->goal=p->state=state;
        if(p->required==p->state)p->required=0;
    }
    a=l->animations.data+32*p->animation;
    /* AnimateItem 420756: emit at the command frame, before applying motion.
       Home's world objects use the ordinary room-conditioned sound path. */
    HomeWorld *audio=l->home_world;unsigned command=tr3_u16(a+30);
    for(unsigned i=0;i<tr3_u16(a+28) && command<l->commands.count;i++){
        unsigned op=tr3_u16(l->commands.data+2*command++),words=op==1?3:(op==2 || op==5 || op==6)?2:0;
        if(command+words>l->commands.count)break;
        const uint8_t *args=l->commands.data+2*command;command+=words;
        if(op==5 && tr3_i16(args)==p->frame && audio && audio->enabled && p->room==255){
            unsigned sound=tr3_u16(args+2)&0x3fff;
            world_audio_event(audio,(Tr3HomeSound){sound,-1,p->x,p->y,p->z,sound==9?2u:0u});
        }else if(op==5 && tr3_i16(args)==p->frame && audio && audio->enabled && (unsigned)p->room<l->room_count){
            unsigned sound=tr3_u16(args+2),condition=sound&0xc000;
            if(!condition || condition==((l->rooms[p->room].flags&1)?0x8000u:0x4000u))
                world_audio_event(audio,(Tr3HomeSound){sound&0x3fff,p->room,p->x,p->y,p->z,0});
        }
    }
    if(p->gravity){p->fall=(int16_t)(p->fall+(p->fall<128?6:1));p->y+=p->fall;}
    else p->speed=(int16_t)((tr3_i32(a+8)+(int64_t)(p->frame-tr3_i16(a+16))*tr3_i32(a+12))>>16);
    p->x+=(p->speed*sine(p->yaw))>>14;p->z+=(p->speed*sine(p->yaw+16384))>>14;
}
static void world_reset_targets(Tr3Home *h){
    HomeWorld *w=h->level->home_world;if(w->targets_reset)return;
    w->course.targets=0;
    for(unsigned i=0;i<w->count;i++){
        Tr3HomeItem *p=w->items+i;if(p->object!=30)continue;
        const uint8_t *model=tr3_model(h->level,30);if(!model)continue;
        Tr3Target t;tr3_target_reset(h->level,&t,tr3_u16(model+16));
        p->animation=t.animation;p->frame=t.frame;p->state=t.state;p->goal=t.goal;
        world_deactivate(w,p);p->active=p->status=p->required=p->roll=p->pitch=p->age=p->flags=p->item_flags[2]=0;p->health=t.health;
        w->course.targets++;
    }
    w->targets_reset=1;
}
static unsigned world_target(Tr3Home *h,Tr3HomeItem *p){
    const uint8_t *model=tr3_model(h->level,30);if(!model)return 0;
    Tr3Target t={p->state,p->goal,p->animation,p->frame,p->health,p->age,p->pitch,p->item_flags[0],p->item_flags[1],p->item_flags[2],p->status,p->hit};
    unsigned events=tr3_target_control(h->level,&t,tr3_u16(model+16));
    if(events&TR3_TARGET_HIT_SOUND)world_sound(h,119,p->room,p->x,p->y,p->z,0);
    if(events&TR3_TARGET_FALL_SOUND)world_sound(h,120,p->room,p->x,p->y,p->z,0);
    if(events&TR3_TARGET_RESET_SOUND)world_sound(h,119,p->room,p->x,p->y,p->z,0x2000004);
    p->state=t.state;p->goal=t.goal;p->animation=t.animation;p->frame=t.frame;p->health=t.health;p->age=t.age;p->pitch=t.pitch;
    p->item_flags[0]=t.velocity;p->item_flags[1]=t.bounces;p->item_flags[2]=t.destroyed;
    HomeWorld *w=h->level->home_world;
    if(events&TR3_TARGET_DIRTY)w->targets_reset=0;
    if((events&TR3_TARGET_CLEAR_AIM) && w->pistols.target==(int)(p-w->items))w->pistols.target=-1;
    if(events&TR3_TARGET_SCORED)w->course.targets--;
    if(events&TR3_TARGET_REMOVE)world_deactivate(w,p);
    if(events&TR3_TARGET_ANIMATE)world_animate(h->level,p);
    return events;
}
static void world_cleanup(Tr3Home *h){
    HomeWorld *w=h->level->home_world;
    /* KillAllCurrentItems 42d9a0 preserves Lara, her extra object and doors. */
    {for(unsigned i=0;i<w->count;i++){Tr3HomeItem *p=w->items+i;if(p->active && p->object!=0 && p->object!=10 && !world_door(p->object) && !(p->flags&0x4000)){p->status=3;p->flags|=0x8000;world_deactivate(w,p);}}
        for(int i=0;i<8;i++)w->fish.shoal[i].on=0;
        memset(w->shell_alive,0,sizeof w->shell_alive);
        if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_CLEANUP,0,&w->control_random);
    }
}
static void world_control(Tr3Home *h){
    h->switch_track=0;
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled)return;
    w->impact_count=0;
    w->audio_count=0;w->flare_light_count=0;w->fixed_active=0;w->fixed_index=w->fixed_target=-1;
    for(unsigned i=0;i<w->count;i++){if(w->items[i].active && !w->active.linked[i])world_activate(w,w->items+i);else if(!w->items[i].active)tr3_active_remove(&w->active,(int)i);}
    if(w->course.running)w->course.ticks++;
    if(w->course.penalty_time>0)w->course.penalty_time--;
    if(w->course.lap_time>0)w->course.lap_time--;
    for(int index=w->active.head,next;index!=-1;index=next){
        next=w->active.next[index];Tr3HomeItem *p=w->items+index;
        if(!p->active)continue;
        if(p->object==24){world_cleanup(h);continue;}
        if(p->object==71){world_monkey_control(h,index);continue;}
        if(p->object==36){world_puna_control(h,index);continue;}
        if(p->object==73){world_tony_control(h,index);continue;}
        if(p->object==60){world_compound_baton_control(h,index);continue;}
        if(p->object==62){world_prisoner_control(h,index);continue;}
        if(p->object==65){world_baton_control(h,index);continue;}
        if(p->object==57){world_sophia_control(h,index);continue;}
        if(p->object==371){world_sophia_bolt(h,p);continue;}
        if(p->object==70){world_shiva_control(h,index);continue;}
        if(p->object==69){world_cobra_control(h,index);continue;}
        if(p->object==28){world_tiger_control(h,index);continue;}
        if(p->object==20){world_axe_control(h,index);continue;}
        if(p->object==21){world_blowpipe_control(h,index);continue;}
        if(p->object==15){if(w->course.vehicle!=index)world_boat_tick(h,p,0,0);continue;}
        if(p->object==17)continue;
        if(p->object==19){world_upv_control(h,index);continue;}
        if(p->object==26){world_diver_control(h,index);continue;}
        if(p->object==32){world_croc_control(h,index);continue;}
        if(p->object==31){world_antarctica_emitter(h,p);continue;}
        if(p->object==42 || p->object==50){world_mines_ranged(h,index);continue;}
        if(p->object==46){world_mines_brute(h,index);continue;}
        if(p->object==49){world_willard(h,index);continue;}
        if(p->object==44){world_tinnos_wasp(h,index);continue;}
        if(p->object==45){world_tinnos_warrior(h,index);continue;}
        if(p->object==47){world_tinnos_nest(h,p);continue;}
        if(p->object==282){world_tinnos_dragon(h,p);continue;}
        if(p->object==370){if(world_active(p))world_animate(h->level,p);else {p->status=3;world_deactivate(w,p);}continue;}
        if(p->object==35){world_lizard_control(h,index);continue;}
        if(p->object==34){world_compy_control(h,index);continue;}
        if(p->object==288){world_raptor_control(h,index);continue;}
        if((p->object==51 || p->object==63)){world_london_gunman_control(h,index);continue;}
        if(p->object==64){world_security_gun(h,index);continue;}
        if(p->object==61){world_compound_gunman_control(h,index);continue;}
        if((p->object==56 || p->object==39)){world_london_guard_control(h,index);continue;}
        if(p->object==25){world_orca_control(h,index);continue;}
        if(p->object==312 || p->object==313){world_area51_missile(h,p);continue;}
        if(p->object==314){if(w->missile_launched)p->goal=2;else p->state=1;world_animate(h->level,p);continue;}
        if(p->object==291){world_area51_laser(h,p);continue;}
        if(p->object==321){world_area51_pulse(h,p);continue;}
        if(p->object==318){world_london_beacon(h,p);continue;}
        if(p->object==110){world_train_control(h,p);continue;}
        if(p->object==101){world_breakable_control(h,p);continue;}
        if(p->object==58){world_cleaner_control(h,index);continue;}
        if(p->object==40 || p->object==37){world_mercenary_control(h,index);continue;}
        if(p->object==287){world_trex_control(h,index);continue;}
        if(p->object==48){world_raptor_emitter(h,p);continue;}
        if(p->object==38){world_carcass_control(h,p);continue;}
        if(p->object==365){world_earthquake_control(h,p);continue;}
        if(p->object==53){world_thug_control(h,index);continue;}
        if((p->object==22 || p->object==41)){world_dog_control(h,index);continue;}
        if(p->object==23){world_rat_control(h,index);continue;}
        if(p->object==27 || p->object==29){world_vulture_control(h,index);continue;}
        if(p->object==350){if(world_active(p))world_animate(h->level,p);continue;}
        if(p->object==322){world_luds_pulse(h,p);continue;}
        if(p->object==373){world_city_box(h,p);continue;}
        if(p->object==295){world_animate(h->level,p);const uint8_t *a=h->level->animations.data+32*p->animation;if(p->frame-tr3_i16(a+16)==80){w->camera_bounce=-150;world_sound(h,105,-1,0,0,0,0);}if(p->status==2)world_deactivate(w,p);continue;}
        if(p->object>=66 && p->object<=68){world_security_laser_control(h,p);continue;}
        if(p->object==292){world_city_fence(h,p);continue;}
        if(p->object==86 || p->object==121){world_luds_pendulum(h,p);continue;}
        if(p->object==106 || p->object==119 || p->object==120 || p->object==83 || p->object==108 || p->object==94 || p->object==107 || p->object==111 || p->object==116){world_temple_trap(h,p);continue;}
        if(p->object==90 || p->object==91){world_dart_control(h,p);continue;}
        if(p->object==180 || p->object==241 || p->object==242 || p->object==240 || p->object==243){world_crystal(h,p);continue;}
        if(p->object==114){world_spike_wall(h,p);continue;}
        if(p->object==88 || p->object==89){world_rolling_ball(h,p);continue;}
        if(p->object==360 || p->object==361){world_creature_control(h,p->object-360);continue;}
        if(p->object==179){world_flare_control(h,p);continue;}
        if(p->object==311){world_grenade_control(h,p);continue;}
        if(p->object==309){world_rocket_control(h,p);continue;}
        if(p->object==310){world_harpoon_control(h,p);continue;}
        if(p->object==127){world_zipline_control(h,p);continue;}
        if(p->object>=97 && p->object<=100){world_block_control(h,p);continue;}
        if(p->object==338 || p->object==339){if(world_active(p))world_fish_control(h,p);continue;}
        if(p->object==30){world_target(h,p);continue;}
        if((p->object>=349 && p->object<=354) || (p->object>=213 && p->object<=220)){if(world_active(p))world_animate(h->level,p);continue;}
        if(p->object==357){
            /* DingDong 42efb0: one sound per fully armed trigger, then clear
               the code bits while retaining the active controller. */
            if((p->flags&0x3e00)==0x3e00){world_sound(h,334,p->room,p->x,p->y,p->z,0);p->flags=(uint16_t)(p->flags-0x3e00);}
            continue;
        }
        if(world_switch(p->object)){
            p->flags|=0x3e00;
            if(!world_active(p) && !(p->flags&0x100)){p->goal=1;p->timer=0;}
        }else if(p->object==139 || p->object==140){
            if(world_active(p)){if(!p->state)p->goal=1;}
            else if(p->state==1)p->goal=0;
        }else if(world_door(p->object)){
            if(world_active(p)){if(p->state==0)p->goal=1;else world_door_open(h->level,p,1);}
            else{if(p->state==1)p->goal=0;else world_door_open(h->level,p,0);}
        }else if(p->object==305 || p->object==319 || p->object==330 || p->object==331 || p->object==332 || p->object==333 || p->object==335 || p->object==336 || p->object==337){
            p->visual_active=world_active(p);
            if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_ITEM,index,&w->control_random);
            continue;
        }
        else if(p->object==347){tr3_bats_create(w->bats,p->x,p->y,p->z,p->yaw>>4,&w->control_random,tr3_nav_random);p->status=3;world_deactivate(w,p);continue;}
        else continue;
        world_animate(h->level,p);
    }


}
static int world_switch_trigger(HomeWorld *w,Tr3HomeItem *p,int timer){
    if(p->status!=2)return !!(p->flags&0x100);
    if(p->state==0 && timer>0){p->timer=timer==1?1:timer*30;p->status=1;}
    else{world_deactivate(w,p);p->status=0;if(p->once)p->flags|=0x100;}
    return 1;
}
static void world_collisions(Tr3Home *h,unsigned keys){
    HomeWorld *w=h->level->home_world;
    if(!w || !w->enabled || !(keys&TR3_ACTION) || h->hands_busy || h->gravity || h->state!=2 || h->animation!=103)return;
    for(unsigned i=0;i<w->count;i++){
        Tr3HomeItem *p=w->items+i;
        if(p->object==130 || !world_switch(p->object) || p->status || (p->flags&0x100) || h->y!=p->y)continue;
        if(abs((int16_t)(h->yaw-p->yaw))>5460 || abs(h->pitch)>1820 || abs(h->roll)>1820)continue;
        int dx=h->x-p->x,dz=h->z-p->z;
        if(abs(dx)>1024 || abs(dz)>1024)continue;
        int x=(dx*sine(p->yaw+16384)-dz*sine(p->yaw))>>14;
        int z=(dz*sine(p->yaw+16384)+dx*sine(p->yaw))>>14;
        if(x < -220 || x>220 || z<292 || z>512)continue;
        h->yaw=p->yaw;
        if(p->object!=129){
            int distance=p->object==117?212:p->object==118?362:292;
            h->x=p->x+((distance*sine(p->yaw))>>14);h->z=p->z+((distance*sine(p->yaw+16384))>>14);h->pitch=h->roll=0;
        }
        int on=p->state==1;
        if(p->object==117){
            /* SwitchCollision 45c170: extra Lara state 4, either direction. */
            const uint8_t *extra=tr3_model(h->level,13);if(!extra)continue;
            set_anim(h,tr3_u16(extra+16),-1);h->state=0;h->goal=4;
            advance(h);w->shiva_lara_extra=2;
        }else{
            set_anim(h,p->object==128?197:p->object==118?(on?195:196):(on?63:64),-1);
            h->state=on?40:41;h->goal=2;
        }
        h->hands_busy=1;
        p->goal=on?0:1;world_activate(w,p);world_animate(h->level,p);return;
    }
}
#include "tr3_home_flip.h"
static int world_triggers_kind(Tr3Home *h,int room,int heavy){
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled)return 0;
    int heavy_activated=0;
    int pad_latched=w->pad_latched;if(!heavy)w->pad_latched=0;
    const Tr3Level *l=h->level;const uint8_t *s=world_sector(l,room,h->x,h->z);
    for(unsigned hops=0;s && s[4]!=255 && hops<l->room_count;hops++)s=world_sector(l,s[4],h->x,h->z);
    if(!s || world_closed(l,s))return 0;
    unsigned at=tr3_u16(s);
    while(at && at<l->floors.count){
        unsigned cmd=tr3_u16(l->floors.data+2*at++),kind=cmd&31;
        if(kind==4){
            if(at>=l->floors.count)return heavy_activated;
            unsigned flags=tr3_u16(l->floors.data+2*at++),type=(cmd>>8)&63;
            int flip=0,flip_available=0,flip_effect=-1,camera_target=-1,timer=flags&255,allowed=heavy?type==5:(type==0 || type==9),switch_off=0;
            if(heavy && type!=5)return heavy_activated;
            /* TestTriggers 421685 and the Lara controller's 43e989 tail:
               contact remains latched across adjacent pad sectors, including
               airborne frames, until a non-pad sector is visited. */
            if(type==1 || type==6){
                w->pad_latched=pad_latched;
                if(h->y==tr3_home_floor(h,h->x,h->y,h->z) && !pad_latched){allowed=1;w->pad_latched=1;}
            }
            if(type==2 || type==3 || type==4){
                if(at>=l->floors.count)return heavy_activated;
                unsigned index=tr3_u16(l->floors.data+2*at++)&1023;
                if(type==2 && index<w->count){
                    Tr3HomeItem *p=w->items+index;
                    if(flags&0x100)p->once=1;
                    allowed=world_switch_trigger(w,p,timer);switch_off=p->state==1;
                }
                /* KeyTrigger 45cd50: consume only after Lara releases her hands. */
                if(type==3 && index<w->count && w->items[index].status==1 && h->hands_busy!=1){w->items[index].status=2;allowed=1;}
                /* PickupTrigger 45cda0 consumes INVISIBLE exactly once. */
                if(type==4 && index<w->count && w->items[index].status==3){
                    w->items[index].status=2;allowed=1;
                }
            }
            while(at<l->floors.count){
                unsigned action=tr3_u16(l->floors.data+2*at++),target=action&1023,op=(action>>10)&15;
                if(op==0 && allowed && target<w->count){
                    Tr3HomeItem *p=w->items+target;
                    /* 421813: these trap controllers consume the raw timer. */
                    if(p->object==86 || p->object==116 || p->object==282){p->item_flags[0]=timer;if(p->object==282)p->health=timer;timer=0;}
                    /* TestTriggers 42175b / 4218cb: anti-triggers clear all
                       code bits and reverse state, with their own once bit.
                       They do not remove the object from the active list. */
                    if(type==6 || type==9){
                        if(!(p->flags&0x80)){
                            p->timer=timer==1?1:timer*30;
                            p->flags&=~0x7e00;
                            if(p->object==365){p->item_flags[0]=0;p->item_flags[1]=100;}
                            if((p->object==338 || p->object==339) && (unsigned)p->health<8)w->fish.shoal[p->health].on=0;
                            if(flags&0x100)p->flags|=0x80;
                        }
                    }else if(!(p->flags&(type==2?0x40:0x100))){
                        if(p->object>=66 && p->object<=68){p->health=timer&7;if(!p->health)p->health=1;timer=0;}
                        if(p->object==338 || p->object==339){p->health=timer&7;fish_setup_level(&w->fish,p->health,w->campaign_level);timer=0;}
                        p->timer=timer==1?1:timer*30;
                        if(type==2){p->flags^=flags&0x3e00;if(flags&0x100)p->flags|=0x40;}
                        else p->flags|=flags&0x3e00;
                        if((p->flags&0x3e00)==0x3e00){
                            if(flags&0x100)p->flags|=0x100;
                            /* 421a10: only a newly activated non-intelligent item sets HeavyTriggered. */
                            if(heavy && !p->active){int intelligent=0;for(int c=0;c<HOME_CREATURES;c++)if(w->creatures[c].index==(int)target)intelligent=1;if(!intelligent)heavy_activated=1;}
                            world_activate_enemy(h,p);
                        }
                    }
                }
                if(op==8 && allowed){int cue=tr3_music_trigger(&w->music,(int)target,flags,!w->campaign_level);if(cue)h->switch_track=cue;}
                if(op==2 && allowed && target<l->cameras.count)w->current_sink=(int)target+1;
                if(allowed && op>=3 && op<=5){flip_available=1;flip|=tr3_flip_request(w->flip_flags+target,w->flipped,(int)op,(int)type,flags);}
                if(op==9 && allowed && (target==5 || target==58))flip_effect=(int)target;
                if(op==10 && allowed && target<8 && !(w->secrets&(1u<<target))){w->secrets|=1u<<target;w->music.ambient_playing=0;h->switch_track=122;}
                if(op==11 && allowed)for(unsigned i=0;i<w->count;i++){
                    Tr3HomeItem *p=w->items+i;
                    if((p->object==29 || p->object==28 || p->object==71 || p->object==69 || p->object==70) && p->status==2 && (tr3_u16(l->items.data+24*i+22)&0x8000)){p->status=3;p->flags|=0x8000;world_deactivate(w,p);}
                }
                /* FinishLevel 421c68; Home gameflow returns to title at 483a10. */
                if(op==7 && allowed)w->completed=1;
                if(op==9 && allowed && target>=28 && target<=37 && target!=32){tr3_course_effect(&w->course,(int)target);if(target==30)world_reset_targets(h);}
                if(op==1 && at<l->floors.count){
                    action=tr3_u16(l->floors.data+2*at++);
                    if(target<l->cameras.count && target<1024){
                        /* RefreshCamera 421370 precedes switch eligibility. */
                        if((int)target==w->fixed_last){w->fixed_index=(int)target;if(w->fixed_timer>=0 && !h->looking)w->fixed_active=1;else w->fixed_timer=-1;}
                        if(allowed && !(w->fixed_flags[target]&0x100) && !h->looking && !(type==2 && timer && switch_off) && ((int)target!=w->fixed_last || type==2)){
                            w->fixed_index=(int)target;w->fixed_timer=(action&255)*30;w->fixed_active=1;
                            if(action&0x100)w->fixed_flags[target]|=0x100;
                        }
                    }
                }
                if(op==6 && target<w->count)camera_target=(int)target;
                if(action&32768)break;
            }
            if(camera_target>=0 && w->fixed_active)w->fixed_target=camera_target;
            if(flip)world_flip(h);
            if(flip_effect==5 && (flip || !flip_available))w->flood_timer=1;
            if(flip_effect==58 && (flip || !flip_available))w->camera_bounce=-350; /* owned 42fa50 */
        }else if(kind==1 || kind==2 || kind==3 || (kind>=7 && kind<=18))at++;
        if(cmd&32768)break;
    }
    return heavy_activated;
}
static void world_triggers(Tr3Home *h,int room){world_triggers_kind(h,room,0);}

void *tr3_home_effect_slots(Tr3Home *h){HomeWorld *w=h->level->home_world;return w && w->enabled?&w->effects:NULL;}

void *tr3_home_effect_records(Tr3Home *h){HomeWorld *w=h->level->home_world;return w && w->enabled?w->shells:NULL;}

int tr3_home_fish(const Tr3Home *h,unsigned index,Tr3FishTriangle out[24]){
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled || index>=w->count)return 0;
    const Tr3HomeItem *p=w->items+index;int n=p->health;
    if((p->object!=338 && p->object!=339) || !p->active || (unsigned)n>=7 || !w->fish.shoal[n].on)return 0;
    int sprite=-1;for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *v=h->level->sequences.data+8*i;if(tr3_u32(v)==296)sprite=tr3_i16(v+6)+(p->object==338?10:11);}
    for(int i=0;i<24;i++){
        const Tr3Fish *f=w->fish.fish+8+24*n+i;Tr3FishTriangle *t=out+i;
        int angle=((tr3_visual_trig[f->swim*128]>>5)+f->angle-2048)&4095,size=(tr3_visual_trig[i*128]>>5)+192;
        int x=p->x+f->x,y=p->y+f->y,z=p->z+f->z;
        int bx=x-((size*tr3_visual_trig[angle*2])>>12),bz=z+((size*tr3_visual_trig[angle*2+1])>>12);
        int vertices[3][3]={{x,y,z},{bx,y-size,bz},{bx,y+size,bz}};memcpy(t->xyz,vertices,sizeof vertices);
        int shade=(angle&1023)-512;shade=shade<0 || shade>512?0:shade<256?shade>>2:(512-shade)>>2;shade+=i;if(shade>128)shade=128;
        t->colour=shade+80;t->flip=n&1;t->sprite=sprite;t->room=p->room;
    }
    return 24;
}

int tr3_home_music(Tr3Home *h,int resume){HomeWorld *w=h->level->home_world;if(!w)return 0;if(resume)w->music.ambient_playing=1;return w->music.ambient;}
int tr3_home_flipped(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w && w->flipped;}

int tr3_home_electrocuted(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w && (w->campaign_reserved&0x20000)!=0;}

int tr3_home_exposure(const Tr3Home *h){HomeWorld *w=h->level->home_world;if(!w || (w->campaign_level!=16 && w->campaign_level!=17))return 600;unsigned saved=w->campaign_reserved>>18;return saved?(int)saved-2:600;}
