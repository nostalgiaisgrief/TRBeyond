#include <windows.h>
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tr3_level.h"
#include "tr3_title_ring.h"
#include "tr3_title_font.h"
#include "tr3_menu_text.h"
#include "tr3_title.h"
#include "ring.h"
#include "tr3_home.h"
#include "tr3_visual_math.h"
#include "tr3_gamma.h"
#include "tr3_water_colours.h"
#include "tr3_sound_options.h"
#include "tr3_sky.h"
#include "tr3_geometry_clip.h"
#include "tr3_picture_fade.h"
#include "tr3_globe.h"

#define PI 3.14159265358979323846
static Tr3Level *level;
static int visual_water_profile,visual_texture_water;
static GLuint water_textures[256];
static GLuint textures[256],mesh_lists,title_picture;
static char asset_root[MAX_PATH];
static char tr3_config_path[MAX_PATH];
static unsigned tr3_saved_records[2][10];
static int font_base;
static Tr3Home home;
static unsigned visual_tick;
static int visual_world_geometry,visual_far_outside,visual_sky_pass;
static int home_geometry_bounds(const uint8_t *frame,const int clip[4]);
static uint16_t *texture_map;
static double visual_view[16];
static int visual_width,visual_height;
static double visual_pixel_scale=1;
static int visual_mesh,visual_water,visual_rotation[9];
static double visual_mesh_matrix[16];
static const uint8_t *visual_normals;
static Tr3LightState visual_light;
static Tr3LightCache visual_cache[1024];
static unsigned visual_cache_tick[1024];
static Tr3LightState visual_cached_light[1024];
static int play_audio,selection_ticks,home_phase,home_test_half_tick;
static double home_simulation_accumulator;
static unsigned home_simulation_actions;
static void home_render_reset(void);
static void home_render_free(void);
static void home_render_capture(void);
static int home_render_pose(int id,int skin,unsigned mask);
static int home_render_hair(int segment);
static int save_screen,save_installing,passport_page,save_available;
static void save_scan(void);
static void save_open(int saving);
static void save_tick(unsigned buttons);
static void save_draw(void);
/* Inventory states 7/8/11/10/9/12/2/13 in the owned PC EXE.
   Home (147) uses the default option handler 4877c3: no auto-confirm. */
enum {TITLE_IDLE,TITLE_SELECTING,TITLE_SELECTED,TITLE_RETURNING,TITLE_CANCEL,TITLE_CLOSING};
static int title_action,title_clock,title_confirmed,loading_presented;
static int loading_clock,loading_clock_reset;
static GLuint loading_picture;
static int option_index,inventory_age,inventory_turn,inventory_direction;
static int16_t inventory_spin[32];
static int inventory_selected,inventory_select_age,record_scroll;
static int inventory_motion,inventory_motion_tick,inventory_destination,inventory_use,inventory_switch_direction,inventory_item_frame;
static int menu_return_age,menu_return_option,menu_return_phase;
static int passport_pose=19;
static void menu_return(int option,int phase){menu_return_age=16;menu_return_option=option;menu_return_phase=phase;}
static Tr3SoundOptions sound_options={10,10,0};
static int sound_screen,sound_age,sound_repeat;
static unsigned sound_held;
enum {HOME_TITLE,HOME_LOAD_FADE_IN,HOME_LOADING,HOME_LOAD_FADE_OUT,HOME_CINEMATIC,HOME_STATISTICS,HOME_PLAY,HOME_INVENTORY,HOME_OPTIONS,HOME_PASSPORT,HOME_RECORDS,HOME_KEYS,HOME_FAILED,HOME_STARTUP,HOME_END_MOVIE,HOME_GLOBE,HOME_LEVEL_MOVIE,HOME_CREDITS};
static void home_ring_to(int phase){inventory_motion=1;inventory_motion_tick=0;inventory_destination=phase;inventory_switch_direction=(phase==HOME_OPTIONS || home_phase==HOME_KEYS)?1:-1;}
static unsigned ending_regions;
static int globe_phase;
static void ending_stats(void);
static void globe_mesh_light(unsigned mesh);
static Tr3Statistics ending_statistics;
static Tr3Carry ending_carry;
static int carry_pending,cinematic_frame,cinematic_half,cinematic_lens[2],ending_released;
/* Original inventory descriptors 4c5e70, 4c5ec0, 4c6500..4c6730. */
static const Tr3TitleItem home_inventory_items[]={
 {146,4352,-1536,0,0,-170,320},{185,3200,2848,0,-32768,38,352},{203,3200,0,0,-8192,0,296},
 {228,7200,-4352,0,0,0,256},{229,7200,-4352,0,0,0,256},{230,7200,-4352,0,0,0,256},{231,7200,-4352,0,0,0,256},
 {209,7200,-4352,0,0,0,256},{210,7200,-4352,0,0,0,256},{211,7200,-4352,0,0,0,256},{212,7200,-4352,0,0,0,256},{201,4032,-7296,0,-4096,0,216},{202,3616,-8160,0,-4096,0,352},
 {186,3200,5120,0,30720,0,228},
 {188,3200,2336,0,-32768,56,322},
 {190,3200,-224,0,-18432,84,296},
 {187,3200,3360,0,-32768,0,362},
 {192,3200,-224,0,14336,56,296},
 {189,3200,-736,0,-19456,58,296},{191,3200,-224,0,14336,56,296},
 {194,3200,-3808,0,0,0,296},{195,3200,-3808,0,0,0,296},{196,3200,-3808,0,0,0,296},
 {197,3200,-3808,0,0,0,296},{198,3200,-3808,0,0,0,296},{199,3200,-3808,0,0,0,296},{200,3200,-3808,0,0,0,296}};
/* Descriptor goal-frame fields in owned table 4c5e70..4c6410. */
static int inventory_frame_goal(int object){
 switch(object){case 185:case 187:case 189:case 190:case 191:case 192:return 11;
 case 186:case 188:return 12;case 203:return 30;case 201:return 25;case 202:return 19;default:return 0;}
}
static int home_inventory_list(int keys,int entries[32]){
 int count=0;for(int i=keys?3:0;i<(keys?11:3);i++)if(tr3_home_inventory_count(&home,home_inventory_items[i].object))entries[count++]=i;if(!keys)for(unsigned i=11;i<sizeof home_inventory_items/sizeof *home_inventory_items;i++)if(tr3_home_inventory_count(&home,home_inventory_items[i].object))entries[count++]=i;return count;
}
static void home_inventory_open(int phase){tr3_home_clock_reset();inventory_motion=inventory_motion_tick=inventory_use=menu_return_age=0;home_phase=phase;inventory_age=0;option_index=inventory_turn=inventory_selected=inventory_select_age=0;memset(inventory_spin,0,sizeof inventory_spin);}
static SDL_AudioStream *music;
static Uint8 *music_pcm;
static int music_size;
static int music_loop=1;
static unsigned music_track;
static int audio_initialized;
static Tr3TitleRing title_ring;
static int16_t title_spin[5];
#include "tr3_sources.h"
static void hybrid_water_filter(void);
#include "tr3_detail.h"
#include "tr3_hybrid_water.h"
#include "tr3_controls.h"
static const char *const title_names[]={"Game","Controls","Sound","Detail Levels","Lara's Home"};

static int asset_path(char path[MAX_PATH],const char *name){
    int category=tr3_source_category(name);
    int n=snprintf(path,MAX_PATH,"%s/%s",category>=0 && tr3_sources[category]?tr3_ps1_root:asset_root,name);
    return n>0 && n<MAX_PATH;
}
int tr3_title_available(const char *root){
    snprintf(tr3_config_path,sizeof tr3_config_path,"%s/Config/TR3/settings.ini",root);
    memset(tr3_sources,0,sizeof tr3_sources);
    const char *dirs[]={"Source/TR3/PC","data_reference_files/TR3/PC/Tomb Raider III"};
    const char *files[]={"data/title.tr2","pix/titleuk.bmp","data/tombpc.dat","audio/cdaudio.wad"};
    for(unsigned i=0;i<2;i++){
        if(snprintf(asset_root,sizeof asset_root,"%s/%s",root,dirs[i])>=MAX_PATH)continue;
        int ok=1;
        for(unsigned j=0;j<4;j++){
            char path[MAX_PATH];
            if(!asset_path(path,files[j]) || GetFileAttributesA(path)==INVALID_FILE_ATTRIBUTES)ok=0;
        }
        if(ok){tr3_sources_load(root);return 1;}
    }
    return 0;
}
static uint16_t tr3_texture_uv(uint16_t raw){return level->ps1_water_tiles?raw:(uint16_t)((raw&0xff00)+(raw&0x80?-1:256));}
static float brightness(int shade){float v=(8192-shade)/8192.f;return v<0?0:v>1?1:v;}
static unsigned mapped_texture(unsigned index){index&=0x7fff;return texture_map?texture_map[index]:index;}
static void visual_rgb_material(int colour,int water,int depth,const uint8_t *material){
    colour=tr3_object_fog(colour,depth);
    unsigned r=tr3_gamma[(colour>>7)&248],g=tr3_gamma[(colour>>2)&248],b=tr3_gamma[(colour&31)*8];
    if(water && !detail_water){r>>=1;g=g*7/8;}
    /* Hardware Gouraud material modulation 408d4e is an eight-bit multiply,
       after conversion of the vertex colour to display RGB. */
    if(material){
        unsigned mr=material[0],mg=material[1],mb=material[2];
        if(water && detail_water){mr=tr3_water_channel(visual_water_profile,0,mr>>3);mg=tr3_water_channel(visual_water_profile,1,mg>>3);mb=tr3_water_channel(visual_water_profile,2,mb>>3);}
        r=r*mr>>8;g=g*mg>>8;b=b*mb>>8;
    }
    glColor3ub((GLubyte)r,(GLubyte)g,(GLubyte)b);
}
static void visual_rgb(int colour,int water,int depth){visual_rgb_material(tr3_room_fog(colour,depth),water,0,NULL);}
static void set_water_texture(uint16_t index,int water){
    visual_texture_water=water;
    const uint8_t *p=level->textures.data+mapped_texture(index)*20;
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,(water && detail_water?water_textures:textures)[tr3_u16(p+2)&0x7fff]);
    unsigned material=tr3_u16(p);
    if(material==1){glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0.5f);}else glDisable(GL_ALPHA_TEST);
    if(material>=2){glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);}
    else{glDisable(GL_BLEND);glDepthMask(GL_TRUE);}
}
static void texcoord(uint16_t index,int vertex){
    const uint8_t *p=level->textures.data+mapped_texture(index)*20+4+vertex*4;
    glTexCoord2f(tr3_texture_uv(tr3_u16(p))/65536.f,tr3_texture_uv(tr3_u16(p+2))/65536.f);
}
static void face_sides(int double_sided){
    glFrontFace(GL_CW);glCullFace(GL_BACK);
    if(double_sided)glDisable(GL_CULL_FACE);else glEnable(GL_CULL_FACE);
}
#include "tr3_visual_blend.h"
static void mesh_faces(const uint8_t **cursor,const uint8_t *vertices,int n,int coloured,const uint8_t *lights){
    int count=tr3_u16(*cursor);*cursor+=2;
    for(int i=0;i<count;i++){
        const uint8_t *p=*cursor;*cursor+=(n+1)*2;
        unsigned texture=tr3_u16(p+n*2);
        if(visual_mesh==2 && coloured && n==3)texture=tr3_sky_triangle_material(texture,i,count,0,tr3_sky_black(level->palette16));
        if(coloured){glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glDisable(GL_BLEND);glDepthMask(GL_TRUE);}else set_water_texture((uint16_t)texture,visual_mesh && visual_mesh!=2 && visual_water);
        face_sides(!coloured && (texture&0x8000));
        visual_face_begin(n,texture,!coloured && (texture&0x8000),coloured);
        for(int j=0;j<n;j++){
            unsigned index=tr3_u16(p+j*2);
            const uint8_t *v=vertices+index*6;
            float light=lights?brightness(tr3_i16(lights+index*2)):.82f;
            if(coloured){
                const uint8_t *rgb=level->palette16+(texture>>8)*4;
                glColor3f(rgb[0]*light/255,rgb[1]*light/255,rgb[2]*light/255);
            }else{
                texcoord((uint16_t)texture,j);
                if(lights && level->ps1_water_tiles){unsigned c=tr3_u16(lights+index*2);glColor3f((c&31)/16.f,((c>>5)&31)/16.f,((c>>10)&31)/16.f);}
                else glColor3f(light,light,light);
            }
            if(visual_mesh){
                int colour=0;
                if(visual_normals){int16_t normal[3];for(int k=0;k<3;k++)normal[k]=tr3_i16(visual_normals+index*6+k*2);colour=tr3_normal_colour(normal,visual_rotation,&visual_light);}
                else if(lights && level->ps1_water_tiles){
                    /* PS1 prelit vertices contain BGR555, not PC shade values.
                       8c0d8 loads this directly into the GTE IRGB register. */
                    unsigned c=tr3_u16(lights+index*2);colour=(int)(((c&31)<<10)|(c&992)|((c>>10)&31));
                }else{
                    int scale=lights?(8191-tr3_i16(lights+index*2))>>5:255;if(!scale)scale=255;
                    for(int k=0;k<3;k++){int channel=(visual_light.ambient[k]*scale)>>11;if(channel>31)channel=31;colour=(colour<<5)|channel;}
                }
                int depth=(int)-(visual_mesh_matrix[2]*tr3_i16(v)+visual_mesh_matrix[6]*tr3_i16(v+2)+visual_mesh_matrix[10]*tr3_i16(v+4)+visual_mesh_matrix[14]);
                if(visual_mesh==2){colour=0x4210;depth=0;}
                /* 487550 loads low BGR555 bits into the red ambient channel. */
                if(visual_mesh==3)colour=((600&31)<<10)|(600&992)|(600>>10);
                visual_rgb_material(colour,visual_water,depth,coloured?level->palette16+(texture>>8)*4:NULL);
            }
            visual_face_vertex(j,tr3_i16(v),tr3_i16(v+2),tr3_i16(v+4));
        }
        visual_face_end();
    }
    glDisable(GL_CULL_FACE);
}
static void compile_mesh(unsigned index){
    const uint8_t *p=level->mesh_data.data+tr3_u32(level->mesh_offsets.data+index*4)+10;
    unsigned count=tr3_u16(p);const uint8_t *vertices=p+2;p=vertices+count*6;
    int normals=tr3_i16(p);p+=2;
    const uint8_t *lights=normals<0 && -normals>=(int)count?p:NULL;
    p+=normals<0?-normals*2:normals*6;
    glNewList(mesh_lists+index,GL_COMPILE);
    mesh_faces(&p,vertices,4,0,lights);mesh_faces(&p,vertices,3,0,lights);
    mesh_faces(&p,vertices,4,1,lights);mesh_faces(&p,vertices,3,1,lights);
    glEndList();
}
static void draw_mesh(unsigned index){
    if(home_phase==HOME_GLOBE)globe_mesh_light(index);
    if(!visual_mesh){glCallList(mesh_lists+index);return;}
    const uint8_t *p=level->mesh_data.data+tr3_u32(level->mesh_offsets.data+index*4)+10;
    unsigned count=tr3_u16(p);const uint8_t *vertices=p+2;p=vertices+count*6;
    int normals=tr3_i16(p);p+=2;const uint8_t *lights=normals<0?p:NULL;visual_normals=normals>0?p:NULL;
    p+=normals<0?-normals*2:normals*6;glGetDoublev(GL_MODELVIEW_MATRIX,visual_mesh_matrix);
    for(int row=0;row<3;row++)for(int col=0;col<3;col++){
        double v=0;for(int k=0;k<3;k++)v+=visual_view[row*4+k]*visual_mesh_matrix[col*4+k];visual_rotation[row*3+col]=(int)lround(v*16384);
    }
    mesh_faces(&p,vertices,4,0,lights);mesh_faces(&p,vertices,3,0,lights);mesh_faces(&p,vertices,4,1,lights);mesh_faces(&p,vertices,3,1,lights);
}
static void rotate_frame(const uint8_t **cursor,const uint8_t *end){
    if(end-*cursor<2)return;
    uint16_t a=tr3_u16(*cursor);*cursor+=2;unsigned x=0,y=0,z=0;
    switch(a>>14){
    case 1:x=a&1023;break;
    case 2:y=a&1023;break;
    case 3:z=a&1023;break;
    default:
        if(end-*cursor<2)return;
        {uint16_t b=tr3_u16(*cursor);*cursor+=2;x=(a>>4)&1023;y=((a&15)<<6)|(b>>10);z=b&1023;}break;
    }
    glRotatef(y*(360.f/1024),0,1,0);glRotatef(x*(360.f/1024),1,0,0);glRotatef(z*(360.f/1024),0,0,1);
}
typedef GLfloat JointMatrix[16];
static int coastal_pose[4];
static Tr3HomeItem *pose_flash_item;
static void home_enemy_flash(unsigned joint);
static int monkey_pose[3],shiva_pose[5],tony_pose[3];
static unsigned pose_mesh(const uint8_t *m,const uint8_t *meshes,unsigned i){
    if(m==tr3_model(level,70) && !((unsigned)shiva_pose[0]&(1u<<i))){const uint8_t *alt=tr3_model(level,122);if(alt && i<tr3_u16(alt+4))return tr3_u16(alt+6)+i;}
    if(m==tr3_model(level,71) && !(monkey_pose[2]&(1u<<i))){const uint8_t *alt=tr3_model(level,(unsigned)monkey_pose[1]);if(alt && i<tr3_u16(alt+4))return tr3_u16(alt+6)+i;}
    return tr3_u16(meshes+6)+i;
}
static void pose_tree(const uint8_t *m,const uint8_t *meshes,const uint8_t *frame,
                      const uint8_t *end,unsigned mask,JointMatrix *joints){
    glPushMatrix();
    if(joints)glLoadIdentity();
    glTranslated(tr3_i16(frame+12),tr3_i16(frame+14),tr3_i16(frame+16));frame+=18;
    unsigned stack=0;
    for(unsigned i=0;i<tr3_u16(m+4);i++){
        if(i){
            const uint8_t *bone=level->trees.data+4*(tr3_u32(m+8)+(i-1)*4);
            unsigned flags=tr3_u32(bone);
            if((flags&1)&&stack){glPopMatrix();stack--;}
            if(flags&2){glPushMatrix();stack++;}
            glTranslated(tr3_i32(bone+4),tr3_i32(bone+8),tr3_i32(bone+12));
        }
        rotate_frame(&frame,end);
        if(m==tr3_model(level,73)){if(i==7){glRotatef(tony_pose[0]*(360.f/65536),0,1,0);glRotatef(tony_pose[1]*(360.f/65536),1,0,0);}if(i==14)glRotatef(tony_pose[2]*(360.f/65536),0,1,0);}
        if(m==tr3_model(level,70) && (i==7 || i==26)){int k=i==7?1:3;glRotatef(shiva_pose[k]*(360.f/65536),0,1,0);glRotatef(shiva_pose[k+1]*(360.f/65536),1,0,0);}
        if((m==tr3_model(level,20) && (i==7 || i==14)) || (m==tr3_model(level,32) && i==8))glRotatef(coastal_pose[0]*(360.f/65536),0,1,0);
        if((m==tr3_model(level,22) || m==tr3_model(level,41)) && i==3){glRotatef(coastal_pose[0]*(360.f/65536),0,1,0);glRotatef(coastal_pose[1]*(360.f/65536),1,0,0);}
        if(m==tr3_model(level,15) && i==2)glRotatef(coastal_pose[0]*(360.f/65536),0,0,1);
        if(m==tr3_model(level,19)){if(i==1 || i==2)glRotatef(coastal_pose[i-1]*(360.f/65536),1,0,0);if(i==3)glRotatef(coastal_pose[2]*(360.f/65536),0,0,1);}
        if(m==tr3_model(level,23) && i==4)glRotatef(coastal_pose[0]*(360.f/65536),0,1,0);
        if(m==tr3_model(level,36)){if(i==5)glRotatef(coastal_pose[0]*(360.f/65536),0,1,0);if(i==8){glRotatef(coastal_pose[1]*(360.f/65536),0,1,0);glRotatef(coastal_pose[2]*(360.f/65536),1,0,0);}}
        if(m==tr3_model(level,35) && (i==2 || i==10))glRotatef(coastal_pose[i==2?0:2]*(360.f/65536),0,1,0);
        if(m==tr3_model(level,288) && (i==21 || i==22 || i==24 || i==26))glRotatef(coastal_pose[i<24?0:2]*(360.f/65536),0,1,0);
        if(m==tr3_model(level,40) || m==tr3_model(level,37) || m==tr3_model(level,51) || m==tr3_model(level,63)){if(i==1){glRotatef(coastal_pose[0]*(360.f/65536),0,1,0);glRotatef(coastal_pose[1]*(360.f/65536),1,0,0);}if(i==8)glRotatef(coastal_pose[2]*(360.f/65536),0,1,0);}
        if(m==tr3_model(level,42)){if(i==9){glRotatef(coastal_pose[0]*(360.f/65536),1,0,0);glRotatef(coastal_pose[1]*(360.f/65536),0,0,1);}if(i==10)glRotatef(coastal_pose[2]*(360.f/65536),0,1,0);}
        if(m==tr3_model(level,50)){if(i==1){glRotatef(coastal_pose[0]*(360.f/65536),0,1,0);glRotatef(coastal_pose[1]*(360.f/65536),1,0,0);}if(i==8)glRotatef(coastal_pose[2]*(360.f/65536),0,1,0);}
        if(m==tr3_model(level,46) || m==tr3_model(level,45)){if(i==1){glRotatef(coastal_pose[0]*(360.f/65536),1,0,0);glRotatef(coastal_pose[1]*(360.f/65536),0,0,1);}if(i==8)glRotatef(coastal_pose[2]*(360.f/65536),0,1,0);}
        if(m==tr3_model(level,60) || m==tr3_model(level,61) || m==tr3_model(level,62) || m==tr3_model(level,65) || m==tr3_model(level,57) || m==tr3_model(level,56) || m==tr3_model(level,39) || m==tr3_model(level,53)){if(i==7){glRotatef(coastal_pose[0]*(360.f/65536),0,1,0);glRotatef(coastal_pose[1]*(360.f/65536),1,0,0);}if(i==14)glRotatef(coastal_pose[2]*(360.f/65536),0,1,0);}
        if(m==tr3_model(level,64)){if(i==1)glRotatef(coastal_pose[0]*(360.f/65536),0,1,0);if(i==2)glRotatef(coastal_pose[1]*(360.f/65536),1,0,0);}
        if(m==tr3_model(level,34) && (i==2 || i==3))glRotatef(coastal_pose[i==2?0:2]*(360.f/65536),0,1,0);
        if(m==tr3_model(level,21) && (i==7 || i==14)){int k=i==7?0:2;glRotatef(coastal_pose[k]*(360.f/65536),0,1,0);glRotatef(coastal_pose[k+1]*(360.f/65536),1,0,0);}
        if(m==tr3_model(level,28) && i==22)glRotatef(monkey_pose[0]*(360.f/65536),0,1,0);
        if(m==tr3_model(level,71) && i==1)glRotatef(monkey_pose[0]*(360.f/65536),0,0,1);
        if(m==tr3_model(level,0) && home_phase>=HOME_LOAD_FADE_OUT && (i==7 || i==14)){
            glRotatef((i==7?home.torso_yaw:home.head_yaw)*(360.f/65536),0,1,0);
            glRotatef((i==7?home.torso_pitch:home.head_pitch)*(360.f/65536),1,0,0);
        }
        if(joints)glGetFloatv(GL_MODELVIEW_MATRIX,joints[i]);
        else {if(i>=32 || (mask&(1u<<i)))draw_mesh(pose_mesh(m,meshes,i));if(pose_flash_item && (m==tr3_model(level,40) || m==tr3_model(level,37) || m==tr3_model(level,51) || m==tr3_model(level,63) || m==tr3_model(level,39)))home_enemy_flash(i);}
    }
    while(stack){glPopMatrix();stack--;}glPopMatrix();
}
enum {LARA_JOINTS=15,POSE_JOINTS=64};
static void lara_pose_between(const uint8_t *model,const uint8_t *frame,size_t stride,
                              GLfloat blend,JointMatrix joints[POSE_JOINTS]){
    JointMatrix second[POSE_JOINTS];
    pose_tree(model,model,frame,frame+stride,0,joints);
    pose_tree(model,model,frame+stride,frame+2*stride,0,second);
    /* The PC interpolates the accumulated joint transforms after traversing
       both frames, so a foot follows its animated hip and knee together. */
    for(unsigned i=0;i<tr3_u16(model+4);i++)for(unsigned j=0;j<16;j++)
        joints[i][j]+=(second[i][j]-joints[i][j])*blend;
}
static int render_pose_joints(int id,int animation,int frame_number,JointMatrix *joints){
 const uint8_t *m=tr3_model(level,id);if(!m || tr3_u16(m+4)>POSE_JOINTS)return 0;
 if(animation<0)animation=tr3_u16(m+16);if((unsigned)animation>=level->animations.count)return 0;
 const uint8_t *a=level->animations.data+32*animation;size_t offset=tr3_u32(a),stride=2u*a[5],bytes=(size_t)level->frames.count*2;
 int rate=a[4],elapsed=frame_number-tr3_u16(a+16),fraction=0;
 if(elapsed>=0 && frame_number<=tr3_u16(a+18) && rate){offset+=(size_t)(elapsed/rate)*stride;fraction=elapsed%rate;}
 if(offset>bytes || bytes-offset<18)return 0;
 const uint8_t *frame=level->frames.data+offset;
 if(!fraction || stride<18 || bytes-offset<2*stride)pose_tree(m,m,frame,level->frames.data+bytes,0,joints);
 else{int remaining=tr3_u16(a+18)-elapsed+fraction;if(remaining<rate)rate=remaining;lara_pose_between(m,frame,stride,(GLfloat)fraction/rate,joints);}
 return tr3_u16(m+4);
}
static void draw_pose(int id,int skin,int animation,int frame_number,unsigned mask){
    const uint8_t *m=tr3_model(level,(unsigned)id);
    if(!m)return;
    if(animation<0)animation=tr3_u16(m+16);
    const uint8_t *meshes=skin==id?m:tr3_model(level,(unsigned)skin);
    if(!meshes || tr3_u16(meshes+4)<tr3_u16(m+4))return;
    if((unsigned)animation>=level->animations.count)return;
    const uint8_t *a=level->animations.data+animation*32;
    size_t offset=tr3_u32(a),stride=2u*a[5],bytes=(size_t)level->frames.count*2;
    int rate=a[4],elapsed=frame_number-tr3_u16(a+16),fraction=0;
    if(elapsed>=0 && frame_number<=tr3_u16(a+18) && rate){
        offset+=(size_t)(elapsed/rate)*stride;
        fraction=elapsed%rate;
    }
    if(offset>bytes || bytes-offset<18)return;
    const uint8_t *frame=level->frames.data+offset,*end=level->frames.data+bytes;
    if(visual_world_geometry && !visual_sky_pass){int clip[]={0,0,visual_width,visual_height};if(!home_geometry_bounds(frame,clip))return;}
    if(home_render_pose(id,skin,mask))return;
    if(tr3_u16(m+4)>POSE_JOINTS || !fraction || stride<18 || bytes-offset<2*stride){
        pose_tree(m,meshes,frame,end,mask,NULL);return;
    }
    /* GetFrames 429db0 shortens the interpolation interval at its tail. */
    int remaining=tr3_u16(a+18)-elapsed+fraction;if(remaining<rate)rate=remaining;
    JointMatrix joints[POSE_JOINTS];
    lara_pose_between(m,frame,stride,(GLfloat)fraction/rate,joints);
    for(unsigned i=0;i<tr3_u16(m+4);i++){
        glPushMatrix();glMultMatrixf(joints[i]);if(i>=32 || (mask&(1u<<i)))draw_mesh(pose_mesh(m,meshes,i));if(pose_flash_item && (id==37 || id==51 || id==39))home_enemy_flash(i);glPopMatrix();
    }
}
static void init_geometry(void){
    free(texture_map);texture_map=malloc(level->textures.count*sizeof *texture_map);
    if(texture_map)for(unsigned i=0;i<level->textures.count;i++)texture_map[i]=(uint16_t)i;
    tr3_surface_init();
    glGenTextures((GLsizei)level->tile_count,textures);glGenTextures((GLsizei)level->tile_count,water_textures);uint8_t pixels[256*256*4];
    for(int bank=0;bank<2;bank++)
    for(uint32_t tile=0;tile<level->tile_count;tile++){
        for(int i=0;i<65536;i++){
            uint16_t c=tr3_u16((bank && level->ps1_water_tiles?level->ps1_water_tiles:level->tiles16)+tile*131072+i*2);
            pixels[i*4]=(uint8_t)(((c>>10)&31)*255/31);pixels[i*4+1]=(uint8_t)(((c>>5)&31)*255/31);
            pixels[i*4+2]=(uint8_t)((c&31)*255/31);
            if(bank && !level->ps1_water_tiles)for(int k=0;k<3;k++)pixels[i*4+k]=(uint8_t)tr3_water_channel(visual_water_profile,k,c>>(10-5*k));
            pixels[i*4+3]=(c&0x8000)?255:0;
        }
        glBindTexture(GL_TEXTURE_2D,bank?water_textures[tile]:textures[tile]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,256,256,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    }
    detail_filter();
}
static void init_meshes(void){
    mesh_lists=glGenLists((GLsizei)level->mesh_offsets.count);
    for(uint32_t i=0;i<level->mesh_offsets.count;i++)compile_mesh(i);
}
static GLuint load_picture_texture(const char *path){
    HBITMAP bitmap=LoadImageA(NULL,path,IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
    if(!bitmap)return 0;
    BITMAP bm;GetObject(bitmap,sizeof bm,&bm);size_t bytes=(size_t)bm.bmWidth*bm.bmHeight*4;
    unsigned char *pixels=malloc(bytes);if(!pixels){DeleteObject(bitmap);return 0;}
    BITMAPINFO info={0};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=bm.bmWidth;info.bmiHeader.biHeight=bm.bmHeight;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    HDC dc=GetDC(NULL);int rows=GetDIBits(dc,bitmap,0,(UINT)bm.bmHeight,pixels,&info,DIB_RGB_COLORS);DeleteObject(bitmap);
    if(!rows){ReleaseDC(NULL,dc);free(pixels);return 0;}
    for(size_t i=0;i<bytes;i+=4){unsigned char b=pixels[i];pixels[i]=pixels[i+2];pixels[i+2]=b;pixels[i+3]=255;}
    GLuint picture;glGenTextures(1,&picture);glBindTexture(GL_TEXTURE_2D,picture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,bm.bmWidth,bm.bmHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);free(pixels);
    ReleaseDC(NULL,dc);return picture;
}

static void draw_glyph(void *unused,const TombTextGlyph *g){
    (void)unused;
    if(g->glyph<0 || g->glyph>=110)return;
    const uint8_t *sp=level->sprites.data+(font_base+g->glyph)*16;
    double sx=g->scale_x/65536.,sy=g->scale_y/65536.;
    double u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.;
    double du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;
    glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);
    glBegin(GL_QUADS);
    for(int k=0;k<4;k++){
        int right=k==1||k==2,bottom=k>=2;
        glTexCoord2d(u+right*du,v+bottom*dv);
        glVertex2d(g->x+sx*tr3_i16(sp+8+4*right),g->y+sy*tr3_i16(sp+10+4*bottom));
    }
    glEnd();
}
void tr3_title_close(TombLauncherStyle *style){
    hybrid_water_clear();
    if(level){
        glDeleteTextures((GLsizei)level->tile_count,textures);
        glDeleteTextures((GLsizei)level->tile_count,water_textures);
        if(mesh_lists)glDeleteLists(mesh_lists,(GLsizei)level->mesh_offsets.count);
        tr3_free(level);level=NULL;
    }
    glDeleteTextures(1,&title_picture);title_picture=mesh_lists=0;
    memset(textures,0,sizeof textures);memset(water_textures,0,sizeof water_textures);
    if(style)memset(style,0,sizeof *style);
}
int tr3_title_style(TombLauncherStyle *style){
    char path[MAX_PATH],error[200];
    if(!asset_path(path,"data/title.tr2") || !(level=tr3_load(path,error,sizeof error)))return 0;
    font_base=-1;
    for(unsigned i=0;i<level->sequences.count;i++){
        const uint8_t *p=level->sequences.data+8*i;
        if(tr3_u32(p)==356)font_base=tr3_i16(p+6);
    }
    if(font_base<0 || (unsigned)font_base+110>level->sprites.count)goto fail;
    for(int i=0;i<110;i++)if(tr3_u16(level->sprites.data+16*(font_base+i))>=level->tile_count)goto fail;
    for(int i=0;i<5;i++)if(!tr3_model(level,tr3_title_items[i].object))goto fail;
    visual_water_profile=tr3_water_profile("TITLE.TR2");init_geometry();
    style->glyph=draw_glyph;style->palette=level->palette;
    return 1;
fail:
    tr3_title_close(style);return 0;
}
static void play_wad(unsigned cue){
    music_track=cue;
    char path[MAX_PATH];unsigned char entry[8];
    FILE *f;
    if(cue>=130 || !asset_path(path,"audio/cdaudio.wad"))return;
    f=fopen(path,"rb");if(!f)return;
    if(!fseek(f,268*cue+260,SEEK_SET) && fread(entry,1,8,f)==8){
        unsigned bytes=tr3_u32(entry),offset=tr3_u32(entry+4);
        if(bytes && bytes<64*1024*1024 && offset>=268*130 && offset<=INT32_MAX && !fseek(f,(long)offset,SEEK_SET)){
            void *raw=malloc(bytes);
            if(raw && fread(raw,1,bytes,f)==bytes){
                SDL_AudioSpec spec;Uint8 *pcm;Uint32 length;
                if(SDL_LoadWAV_IO(SDL_IOFromConstMem(raw,bytes),true,&spec,&pcm,&length)){
                    if(length && length<=INT32_MAX && (audio_initialized || (audio_initialized=SDL_InitSubSystem(SDL_INIT_AUDIO)))){
                        if(music)SDL_DestroyAudioStream(music);
                        SDL_free(music_pcm);music_pcm=NULL;music_size=0;
                        music=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,NULL,NULL);
                        if(music){
                            music_pcm=pcm;pcm=NULL;music_size=(int)length;
                            SDL_SetAudioStreamGain(music,tr3_music_volume(sound_options.music)/255.f);
                            SDL_PutAudioStreamData(music,music_pcm,music_size);
                            SDL_ResumeAudioStreamDevice(music);
                        }
                    }
                    SDL_free(pcm);
                }
            }
            free(raw);
        }
    }
    fclose(f);
}
static void music_tick(void){
    if(!music)return;
    if(music_loop){if(SDL_GetAudioStreamQueued(music)<music_size/2)SDL_PutAudioStreamData(music,music_pcm,music_size);}
    else if(SDL_GetAudioStreamQueued(music)==0 && SDL_GetAudioStreamAvailable(music)==0 && home_phase>=HOME_PLAY){
        int ambient=tr3_home_music(&home,1);if(ambient){play_wad((unsigned)ambient);music_loop=1;}
    }
}
static void start_music(void){
    music_loop=1;
    char path[MAX_PATH];unsigned char header[340];
    if(!asset_path(path,"data/tombpc.dat"))return;
    FILE *f=fopen(path,"rb");if(!f)return;
    int ok=fread(header,1,sizeof header,f)==sizeof header;fclose(f);
    if(ok && tr3_u32(header)==3)play_wad(tr3_u16(header+338));
}
static int tr3_source_change(int category){
    tr3_sources[category]^=1;char path[MAX_PATH],error[200];
    if(category==0){
        Tr3Level *next=NULL;int font=-1;
        if(asset_path(path,"data/title.tr2"))next=tr3_load(path,error,sizeof error);
        if(next)for(unsigned i=0;i<next->sequences.count;i++){const uint8_t *p=next->sequences.data+8*i;if(tr3_u32(p)==356)font=tr3_i16(p+6);}
        int valid=next && font>=0 && (unsigned)font+110<=next->sprites.count;
        if(valid)for(int i=0;i<5;i++)if(!tr3_model(next,tr3_title_items[i].object))valid=0;
        if(!valid){tr3_free(next);tr3_sources[category]^=1;return 0;}
        if(level){glDeleteTextures((GLsizei)level->tile_count,textures);glDeleteTextures((GLsizei)level->tile_count,water_textures);if(mesh_lists)glDeleteLists(mesh_lists,(GLsizei)level->mesh_offsets.count);tr3_free(level);}
        level=next;font_base=font;visual_water_profile=tr3_water_profile("TITLE.TR2");init_geometry();init_meshes();
    }else if(category==1){
        GLuint next=asset_path(path,"pix/titleuk.bmp")?load_picture_texture(path):0;
        if(!next){tr3_sources[category]^=1;return 0;}glDeleteTextures(1,&title_picture);title_picture=next;
    }else if(category==2 && play_audio)play_wad(music_track);
    return 1;
}
#include "tr3_home_sound.h"
#include "tr3_new_game.h"
#include "tr3_startup.h"
static int title_begin(int play_music,int startup){
    TombLauncherStyle style={0};char path[MAX_PATH];
    if(!tr3_title_style(&style))return 0;
    if(!asset_path(path,"pix/titleuk.bmp") || !(title_picture=load_picture_texture(path))){
        tr3_title_close(NULL);return 0;
    }
    init_meshes();
    play_audio=play_music;selection_ticks=0;home_phase=HOME_TITLE;tr3_home_clock_reset();
    title_action=TITLE_IDLE;title_clock=title_confirmed=loading_presented=0;
    loading_clock=loading_clock_reset=0;
    inventory_motion=inventory_motion_tick=inventory_use=menu_return_age=0;passport_pose=19;
    sound_screen=sound_age=sound_repeat=0;sound_held=0;c_load();detail_load();detail_filter();
    if(!campaign_catalog())return 0;
    save_scan();
    ng_page=ng_age=title_quit=start_level=carry_pending=save_screen=passport_page=0;
    sound_options=(Tr3SoundOptions){10,10,0};
    if(play_audio){
        unsigned m=GetPrivateProfileIntA("Sound","Music",10,tr3_config_path),e=GetPrivateProfileIntA("Sound","Effects",10,tr3_config_path);
        sound_options.music=m<=10?(int)m:10;sound_options.effects=e<=10?(int)e:10;
    }
    memset(title_spin,0,sizeof title_spin);
    tr3_title_ring_init(&title_ring,0);
    if(startup && tr3_startup_begin())return 1;
    if(play_music)start_music();play_home_effect_flags(111,-1,0,0,0,2);return 1;
}
int tr3_title_begin(int play_music){return title_begin(play_music,0);}
int tr3_title_launch(int play_music){return title_begin(play_music,1);}
void tr3_title_end(void){
    home_render_free();
    tomb_render_surface_free(&detail_surface);tomb_render_surface_free(&detail_aspect_surface);
    startup_close();
    free(texture_map);texture_map=NULL;visual_mesh=0;
    free(blend_faces);blend_faces=NULL;blend_count=blend_capacity=0;
    clear_home_sound();
    if(music){SDL_DestroyAudioStream(music);music=NULL;}
    SDL_free(music_pcm);music_pcm=NULL;music_size=0;
    if(audio_initialized){SDL_QuitSubSystem(SDL_INIT_AUDIO);audio_initialized=0;}
    glDeleteTextures(1,&loading_picture);loading_picture=0;
    tr3_title_close(NULL);
    memset(&home,0,sizeof home);
}
#include "tr3_home_render.h"
void tr3_title_tick(unsigned buttons){
    if(home_phase==HOME_STARTUP || home_phase==HOME_END_MOVIE || home_phase==HOME_LEVEL_MOVIE){startup_tick(buttons);return;}
    if(home_phase==HOME_GLOBE){globe_tick(buttons);return;}
    if(home_phase==HOME_FAILED || c_paused)return;
    if(home_phase==HOME_PLAY && home.health<=0 && !save_screen){home_death_buttons|=buttons;music_tick();return;}
    if(save_screen){save_tick(buttons);music_tick();return;}
    if(home_phase==HOME_CREDITS){credits_tick();music_tick();return;}
    if(home_phase==HOME_CINEMATIC || home_phase==HOME_STATISTICS){ending_tick(buttons);music_tick();return;}
    if(menu_return_age){
        menu_return_age--;
        if(home_phase>=HOME_PLAY){inventory_select_age=menu_return_age;if(!menu_return_age){inventory_selected=0;home_phase=menu_return_phase;}}
        music_tick();return;
    }
    if(inventory_motion==3 || inventory_motion==4){
        int goal=inventory_frame_goal(inventory_use);
        if(inventory_motion==3){
            if(inventory_select_age<16)inventory_select_age++;
            if(inventory_item_frame<goal)inventory_item_frame++;
            if(inventory_select_age==16 && inventory_item_frame==goal)inventory_motion=4;
        }else{
            if(inventory_select_age)inventory_select_age--;
            if(inventory_item_frame)inventory_item_frame--;
            if(!inventory_select_age && !inventory_item_frame){inventory_selected=0;home_ring_to(HOME_PLAY);}
        }
        music_tick();return;
    }
    if(inventory_motion){
        int duration=inventory_destination==HOME_PLAY?32:24;
        int tick=++inventory_motion_tick;
        inventory_age=inventory_motion==1?32-32*tick/duration:32*tick/duration;
        if(tick==duration){
            if(inventory_motion==1 && inventory_destination==HOME_PLAY){
                inventory_motion=0;home_phase=HOME_PLAY;
                if(inventory_use)tr3_home_inventory_select(&home,inventory_use);else tr3_home_inventory_cancel(&home);
                inventory_use=0;c_block_all();
            }else if(inventory_motion==1){int destination=inventory_destination;home_inventory_open(destination);inventory_destination=destination;inventory_motion=2;}
            else{inventory_motion=0;inventory_age=32;}
        }
        music_tick();return;
    }
    if(ng_page){ng_tick(buttons);music_tick();return;}
    if(c_screen){c_tick(buttons);music_tick();return;}
    if(detail_screen){detail_tick(buttons);music_tick();return;}
    if(sound_screen){
        if(sound_age<16){sound_age++;if(home_phase>=HOME_PLAY)inventory_select_age=sound_age;return;}
        if(buttons&(TOMB_RING_BACK|TOMB_RING_SELECT)){
            sound_screen=0;menu_return(2,HOME_OPTIONS);return;
        }
        unsigned edge=((buttons&16)?1:0)|((buttons&32)?2:0);
        unsigned held=sound_held|((buttons&TOMB_RING_LEFT)?4:0)|((buttons&TOMB_RING_RIGHT)?8:0);
        if(sound_repeat)sound_repeat--;
        if(tr3_sound_options_step(&sound_options,edge,sound_repeat?0:held)){
            sound_repeat=11;
            if(music)SDL_SetAudioStreamGain(music,tr3_music_volume(sound_options.music)/255.f);
            home_sound_set_volume();sound_options_save();
            play_home_effect(115,home_phase>=HOME_PLAY?home.room:0,home.x,home.y,home.z);
        }
        music_tick();
        return;
    }
    if(home_phase>=HOME_LOAD_FADE_IN && home_phase<=HOME_LOAD_FADE_OUT){
        if(home_phase==HOME_LOAD_FADE_OUT)return; /* Render-time elapsed clock. */
        /* Do not consume this phase during multiple catch-up ticks before
           the loading picture has reached SwapBuffers. */
        if(!loading_presented)return;
        loading_presented=0;
        if(home_phase==HOME_LOAD_FADE_IN){
            if(++loading_clock==32)home_phase=HOME_LOADING;
        }else if(home_phase==HOME_LOADING){
            if(!home_enter())home_phase=HOME_FAILED;
            else{home_phase=HOME_LOAD_FADE_OUT;loading_clock=0;loading_clock_reset=1;}
        }
        return;
    }
    if(home_phase>=HOME_PLAY){
        if(inventory_age<32)inventory_age++;
        if(inventory_selected && inventory_select_age<16)inventory_select_age++;
        int entries[32],ring_count=(home_phase==HOME_INVENTORY || home_phase==HOME_RECORDS || home_phase==HOME_KEYS)?home_inventory_list(home_phase==HOME_KEYS,entries):4;
        if(ring_count<1)ring_count=1;
        for(int i=0;i<ring_count;i++)if(i==option_index && !inventory_turn && !inventory_selected)inventory_spin[i]=(int16_t)(inventory_spin[i]+256);
        if(inventory_turn && !--inventory_turn)option_index=(option_index+inventory_direction+ring_count)%ring_count;
        if(home_phase!=HOME_PLAY && (inventory_age<32 || inventory_turn))return;
        if(buttons&TOMB_RING_BACK){
            /* Passport option 487be0 ignores deselect in death mode 5. */
            if(home.health<=0)return;
            if(home_phase==HOME_RECORDS){menu_return(option_index,HOME_INVENTORY);}
            else if(home_phase==HOME_PASSPORT){menu_return(0,HOME_OPTIONS);}
            else if(home_phase==HOME_PLAY)home_inventory_open(HOME_INVENTORY);
            else {home_ring_to(HOME_PLAY);}
            return;
        }
        if(inventory_age<32 || inventory_turn)return;
        if(home_phase==HOME_INVENTORY || home_phase==HOME_KEYS){
            if(buttons&32){home_ring_to(home_phase==HOME_KEYS?HOME_INVENTORY:HOME_OPTIONS);}
            else if((buttons&16) && home_phase==HOME_INVENTORY){int keys[32];if(home_inventory_list(1,keys))home_ring_to(HOME_KEYS);}
            else if((buttons&(TOMB_RING_LEFT|TOMB_RING_RIGHT)) && ring_count>1){inventory_direction=buttons&TOMB_RING_LEFT?1:-1;inventory_turn=24;}
            else if(buttons&TOMB_RING_SELECT){
                int object=home_inventory_items[entries[option_index]].object;
                if(object==146){home_phase=HOME_RECORDS;inventory_selected=1;inventory_select_age=record_scroll=0;}
                else{inventory_use=object;inventory_motion=3;inventory_selected=1;inventory_select_age=inventory_item_frame=0;}
            }
        }
        else if(home_phase==HOME_RECORDS){
            Tr3Course c;if(tr3_home_course(&home,&c)){
                Tr3RecordRow rows[24];int count=tr3_course_records(&c,rows);
                if((buttons&16) && record_scroll>0)record_scroll--;
                if((buttons&32) && record_scroll+7<count)record_scroll++;
            }
        }
        else if(home_phase==HOME_OPTIONS){
            if(buttons&16)home_ring_to(HOME_INVENTORY);
            else if(buttons&(TOMB_RING_LEFT|TOMB_RING_RIGHT)){
                inventory_direction=buttons&TOMB_RING_LEFT?1:-1;inventory_turn=24;
            }else if(buttons&TOMB_RING_SELECT){
                if(option_index==0){home_phase=HOME_PASSPORT;passport_page=1;passport_pose=19;inventory_selected=1;inventory_select_age=0;}
                else if(option_index==1){c_open();inventory_selected=1;inventory_select_age=0;}
                else if(option_index==3){detail_open();inventory_selected=1;inventory_select_age=0;}
                else if(option_index==2){sound_screen=1;sound_age=sound_repeat=0;sound_options.row=0;inventory_selected=1;inventory_select_age=0;}
            }
        }else if(home_phase==HOME_PASSPORT){
            int goal=14+5*passport_page;passport_pose+=passport_pose<goal?1:passport_pose>goal?-1:0;
            if((buttons&TOMB_RING_LEFT) && passport_page>0)passport_page=home.health<=0?0:passport_page-1;
            if((buttons&TOMB_RING_RIGHT) && passport_page<2)passport_page=home.health<=0?2:passport_page+1;
            if(buttons&TOMB_RING_SELECT){
                if(passport_page<2)save_open(passport_page==1);
                else{tr3_title_end();if(!tr3_title_begin(play_audio))home_phase=HOME_FAILED;}
            }
        }
        return;
    }
    music_tick();
    if(title_action!=TITLE_IDLE){
        /* 4358ad: align to the descriptor yaw in 1024-unit steps, including
           its low-bit mask. Do not unwind to the old idle angle on cancel. */
        if(title_action<=TITLE_CANCEL && title_spin[title_ring.current]){
            int delta=-title_spin[title_ring.current];
            title_spin[title_ring.current]=(int16_t)((title_spin[title_ring.current]+(delta>0 && delta<32768?1024:-1024))&0xfc00);
        }else if(title_action==TITLE_CLOSING)title_spin[title_ring.current]=(int16_t)(title_spin[title_ring.current]+256);
        switch(title_action){
        case TITLE_SELECTING:
            if(++selection_ticks==16)title_action=TITLE_SELECTED;
            break;
        case TITLE_SELECTED:
            if(title_spin[title_ring.current])break;
            if(buttons&(TOMB_RING_BACK|TOMB_RING_SELECT)){
                title_confirmed=!(buttons&TOMB_RING_BACK);
                title_action=TITLE_RETURNING;
            }
            break;
        case TITLE_RETURNING:
            if(!--selection_ticks){
                title_action=title_confirmed?TITLE_CLOSING:TITLE_CANCEL;title_clock=0;
                if(!title_confirmed)play_home_effect_flags(112,-1,0,0,0,2);
            }
            break;
        case TITLE_CANCEL:
            if(++title_clock==16)title_action=TITLE_IDLE;
            break;
        case TITLE_CLOSING:
            /* 436548: 32 steps, radius 0, camera Y -1536, yaw -32768. */
            title_ring.radius-=21;title_ring.camera_y-=40;
            title_ring.yaw=(int16_t)(title_ring.yaw-1024);
            if(++title_clock==32){
                title_ring.radius=0;title_ring.camera_y=-1536;
                /* Hardware path 48bd7b retains the title picture. The next
                   picture uses 48afd0 to crossfade, rather than black. */
                if(music){SDL_DestroyAudioStream(music);music=NULL;}
                SDL_free(music_pcm);music_pcm=NULL;music_size=0;
                char path[MAX_PATH];
                if(asset_path(path,campaign_levels[start_level].picture))loading_picture=load_picture_texture(path);
                home_phase=loading_picture?HOME_LOAD_FADE_IN:HOME_FAILED;
                loading_presented=loading_clock=0;
                if(start_level==16 && home_phase!=HOME_FAILED && startup_open_movie(START_ANTARCTICA))home_phase=HOME_LEVEL_MOVIE;
            }
            break;
        }
        return;
    }
    if(title_ring.current==0 && !title_ring.opening && !title_ring.remaining && (buttons&TOMB_RING_SELECT)){ng_open();play_home_effect_flags(111,-1,0,0,0,2);return;}
    if(title_ring.current==1 && !title_ring.opening && !title_ring.remaining && (buttons&TOMB_RING_SELECT)){c_open();return;}
    if(title_ring.current==2 && !title_ring.opening && !title_ring.remaining && (buttons&TOMB_RING_SELECT)){
        sound_screen=1;sound_age=sound_repeat=0;sound_options.row=0;return;
    }
    if(title_ring.current==3 && !title_ring.opening && !title_ring.remaining && (buttons&TOMB_RING_SELECT)){detail_open();return;}
    if(title_ring.current==4 && !title_ring.opening && !title_ring.remaining && (buttons&TOMB_RING_SELECT)){
        start_level=0;selection_ticks=0;title_action=TITLE_SELECTING;
        play_home_effect_flags(109,-1,0,0,0,2);return;
    }
    if(!title_ring.opening && !title_ring.remaining && (buttons&(TOMB_RING_LEFT|TOMB_RING_RIGHT)))
        play_home_effect_flags(108,-1,0,0,0,2);
    if(buttons&TOMB_RING_LEFT)tr3_title_ring_rotate(&title_ring,1);
    else if(buttons&TOMB_RING_RIGHT)tr3_title_ring_rotate(&title_ring,-1);
    tr3_title_ring_tick(&title_ring);
    for(int i=0;i<5;i++){
        if(i==title_ring.current && !title_ring.remaining)title_spin[i]=(int16_t)(title_spin[i]+256);
        else if(title_spin[i]>0)title_spin[i]-=title_spin[i]<256?title_spin[i]:256;
        else if(title_spin[i]<0)title_spin[i]+=title_spin[i]>-256?-title_spin[i]:256;
    }
}
static void title_draw_scene(int w,int h){
    if(home_phase==HOME_STARTUP || home_phase==HOME_END_MOVIE || home_phase==HOME_LEVEL_MOVIE){startup_draw(w,h);return;}
    if(home_phase==HOME_GLOBE){globe_draw(w,h);return;}
    if(save_screen){int screen=save_screen;save_screen=0;title_draw_scene(w,h);save_screen=screen;detail_ui_viewport(w,h);save_draw();glViewport(0,0,w,h);return;}
    if(home_phase==HOME_FAILED)return;
    if(home_phase==HOME_CINEMATIC){home_draw(w,h);return;}
    if(home_phase==HOME_CREDITS){credits_draw(w,h);return;}
    if(home_phase==HOME_STATISTICS){ending_draw();return;}
    if(home_phase>=HOME_PLAY){home_draw(w,h);if(c_paused){detail_ui_viewport(w,h);glDisable(GL_DEPTH_TEST);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();home_menu_panel(200,40,230);home_menu_text("Paused",240,0);glViewport(0,0,w,h);}return;}
    int overlay=home_phase==HOME_LOAD_FADE_OUT;
    if(overlay)home_draw(w,h);
    int full_w=w,full_h=h,cw=w,ch=h;
    if(cw*3>ch*4)cw=ch*4/3;else ch=cw*3/4;
    int full_cw=cw,full_ch=ch;
    int loading=home_phase>=HOME_LOAD_FADE_IN && home_phase<=HOME_LOAD_FADE_OUT;
    if(!loading){detail_extent(full_w,full_h,&w,&h);cw=(int)((int64_t)full_cw*w/full_w);ch=(int)((int64_t)full_ch*h/full_h);}
    if(!cw||!ch)return;
    glViewport((w-cw)/2,(h-ch)/2,cw,ch);
    glDisable(GL_SCISSOR_TEST);glClearColor(0,0,0,1);glDepthMask(GL_TRUE);
    if(!overlay)glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);glDisable(GL_CULL_FACE);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    float fade=(32-title_ring.opening)/32.f;
    /* 48c0a0 draws the retained picture over the game scene via 48ada0.
       4ce40c is 64: alpha falls by four per original timing unit. */
    if(loading)fade=overlay?tr3_picture_alpha(loading_clock)/255.f:1;
    if(home_phase==HOME_LOAD_FADE_IN){
        /* 48afd0 draws old then new, each with its own alpha, over black. */
        float incoming=loading_clock==32?1:loading_clock*8/255.f;
        glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,title_picture);
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(1,1,1,1-incoming);
        glBegin(GL_QUADS);
        glTexCoord2f(0,1);glVertex2i(0,0);glTexCoord2f(1,1);glVertex2i(640,0);
        glTexCoord2f(1,0);glVertex2i(640,480);glTexCoord2f(0,0);glVertex2i(0,480);glEnd();
        fade=incoming;
    }
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,loading?loading_picture:title_picture);glColor3f(fade,fade,fade);
    if(overlay || home_phase==HOME_LOAD_FADE_IN){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(1,1,1,fade);}
    glBegin(GL_QUADS);
    glTexCoord2f(0,1);glVertex2i(0,0);glTexCoord2f(1,1);glVertex2i(640,0);
    glTexCoord2f(1,0);glVertex2i(640,480);glTexCoord2f(0,0);glVertex2i(0,480);glEnd();
    glDisable(GL_BLEND);
    if(loading)return;
    glEnable(GL_DEPTH_TEST);glMatrixMode(GL_PROJECTION);glLoadIdentity();
    double top=16*tan(80*PI/360)*.75;glFrustum(-top*full_cw/full_ch,top*full_cw/full_ch,-top,top,16,4096);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    double pitch=atan2(-96-title_ring.camera_y,598)-1024*2*PI/65536.;
    glRotated(pitch*180/PI,1,0,0);glScaled(-1,-1,1);glTranslated(0,-title_ring.camera_y,-title_ring.radius-598);
    glRotated(title_ring.yaw*360./65536.,0,1,0);
    for(int i=0;i<5;i++){
        glPushMatrix();glRotated(i*13107*360./65536.,0,1,0);glTranslated(title_ring.radius,0,0);
        glRotated(90,0,1,0);
        double selected=i==4 && title_ring.current==4?fmin(1.,selection_ticks/16.):i==menu_return_option && menu_return_age?menu_return_age/16.:i==3 && detail_screen?detail_age/16.:i==2 && sound_screen?sound_age/16.:i==1 && c_screen?c_age/16.:i==0 && ng_page?ng_age/16.:i==0 && title_ring.current==0?fmin(1.,selection_ticks/16.):0;
        glRotated(selected*tr3_title_items[i].pt_select*360./65536.,1,0,0);
        glTranslated(0,selected*tr3_title_items[i].ytrans,selected*tr3_title_items[i].ztrans);
        glRotated((i==4?title_spin[i]:(1-selected)*title_spin[i]+selected*tr3_title_items[i].y_select)*360./65536.,0,1,0);
        glRotated(selected*(tr3_title_items[i].x_select-tr3_title_items[i].x_idle)*360./65536.,1,0,0);
        glRotated(tr3_title_items[i].x_idle*360./65536.,1,0,0);
        if(i==0 && selected>0){
            const uint8_t *m=tr3_model(level,145);
            if(m && tr3_u16(m+16)<level->animations.count){const uint8_t *a=level->animations.data+32*tr3_u16(m+16);draw_pose(145,145,-1,tr3_u16(a+16)+(int)(ng_passport_pose*selected),59);}
        }else draw_pose(tr3_title_items[i].object,tr3_title_items[i].object,-1,-1,~0u);
        glPopMatrix();
    }
    detail_present(w,h,full_w,full_h);
    glViewport((full_w-full_cw)/2,(full_h-full_ch)/2,full_cw,full_ch);
    if(!menu_return_age && !detail_screen && !sound_screen && !c_screen && !ng_page && !title_ring.opening && !title_ring.remaining && title_action<TITLE_RETURNING){
        glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
        glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.1f);
        home_menu_text(title_names[title_ring.current],432,0);
    }
    if((detail_screen && detail_age==16) || (sound_screen && sound_age==16) || (c_screen && c_age==16) || ng_page){
        glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
        if(ng_page)ng_draw();else if(c_screen)c_draw();else if(detail_screen)detail_draw();else sound_options_draw();
    }
}
void tr3_title_draw(int w,int h){
    if(w<1 || h<1)return;
    int full_w=w,full_h=h;
    if(detail_force43)tomb_render_fit43(&w,&h);
    title_draw_scene(w,h);
    tomb_render_center(&detail_aspect_surface,w,h,full_w,full_h);
}
void tr3_title_presented(int frame_ticks){
    if(home_phase==HOME_STARTUP){startup_present();return;}
    if(home_phase==HOME_LOAD_FADE_OUT){
        loading_clock=tr3_picture_advance(loading_clock,frame_ticks);
        if(loading_clock>=64){
            glDeleteTextures(1,&loading_picture);loading_picture=0;home_phase=HOME_PLAY;
        }
    }else if(home_phase==HOME_LOAD_FADE_IN || home_phase==HOME_LOADING)loading_presented=1;
}
int tr3_title_clock_reset(void){int reset=loading_clock_reset;loading_clock_reset=0;return reset;}
#include "tr3_startup_test.h"
int tr3_title_home_test(int w,int h){
    /* Exercise production input/render/load paths with the window hidden.
       In particular, arbitrarily many update ticks must not auto-confirm
       Home or consume a loading picture which has never been presented. */
    /* This test must run with audio enabled: decoding alone did not catch
       the opening sound accessing an uninitialized Home RNG. */
    int opening_voice=0;
    for(unsigned i=0;i<32;i++)if(home_voices[i].stream && home_voices[i].sound==111)opening_voice=1;
    if(!play_audio || !music || !opening_voice)return 0;
    for(unsigned id=108;id<=112;id++)if(id!=110 && !load_home_effect(id))return 0;
    for(int i=0;i<24;i++)tr3_title_tick(i?0:TOMB_RING_RIGHT);
    if(title_ring.current!=4)return 0;
    tr3_title_tick(TOMB_RING_SELECT);
    for(int i=0;i<600;i++)tr3_title_tick(0);
    if(home_phase!=HOME_TITLE || title_action!=TITLE_SELECTED || selection_ticks!=16)return 0;
    tr3_title_draw(w,h);
    tr3_title_tick(TOMB_RING_BACK|TOMB_RING_SELECT);
    for(int i=0;i<32;i++)tr3_title_tick(0);
    if(title_action!=TITLE_IDLE || selection_ticks || title_ring.radius!=688)return 0;
    /* Cancellation restores navigation. */
    for(int i=0;i<24;i++)tr3_title_tick(i?0:TOMB_RING_LEFT);
    if(title_ring.current!=0)return 0;
    for(int i=0;i<24;i++)tr3_title_tick(i?0:TOMB_RING_RIGHT);
    tr3_title_tick(TOMB_RING_SELECT);
    /* Early confirmation during movement is discarded. */
    tr3_title_tick(TOMB_RING_SELECT);
    for(int i=0;i<30;i++)tr3_title_tick(0);
    if(title_action!=TITLE_SELECTED)return 0;
    tr3_title_tick(TOMB_RING_SELECT);
    for(int i=0;i<16;i++)tr3_title_tick(0);
    if(title_action!=TITLE_CLOSING || selection_ticks)return 0;
    int yaw=title_ring.yaw;
    for(int i=0;i<32;i++){
        tr3_title_tick(0);tr3_title_draw(w,h);
        if(i<31 && title_ring.radius!=688-21*(i+1))return 0;
    }
    if(home_phase!=HOME_LOAD_FADE_IN || title_ring.radius || title_ring.camera_y!=-1536 || title_ring.yaw!=(int16_t)(yaw-32768))return 0;
    if(music || music_pcm || music_size)return 0;
    for(int i=0;i<600;i++)tr3_title_tick(0);
    if(home_phase!=HOME_LOAD_FADE_IN || loading_clock || !loading_picture)return 0;
    GLuint picture=loading_picture;
    unsigned char fade_pixels[3][8*8*3];
    for(int i=0;i<3;i++){
        loading_clock=i*16;tr3_title_draw(w,h);glFinish();
        glReadPixels(w/2-4,h/2-4,8,8,GL_RGB,GL_UNSIGNED_BYTE,fade_pixels[i]);
    }
    for(unsigned i=0;i<sizeof fade_pixels[0];i++){
        double a=128./255,expected=fade_pixels[0][i]*(1-a)*(1-a)+fade_pixels[2][i]*a;
        if(fabs(fade_pixels[1][i]-expected)>3)return 0;
    }
    loading_clock=0;
    for(int i=0;i<32;i++){
        if(home_phase!=HOME_LOAD_FADE_IN || loading_clock!=i || home.level)return 0;
        tr3_title_draw(w,h);glFinish();tr3_title_presented(1);tr3_title_tick(0);
    }
    if(home_phase!=HOME_LOADING)return 0;
    /* Full brightness must be presented before the blocking load. */
    for(int i=0;i<600;i++)tr3_title_tick(0);
    if(home_phase!=HOME_LOADING || home.level)return 0;
    tr3_title_draw(w,h);glFinish();tr3_title_presented(1);tr3_title_tick(0);
    if(home_phase!=HOME_LOAD_FADE_OUT || home.room!=55 || loading_picture!=picture || !glIsTexture(picture))return 0;
    if(!tr3_title_clock_reset() || tr3_title_clock_reset())return 0;
    for(int i=0;i<3;i++){
        loading_clock=i*32;
        tr3_title_draw(w,h);glFinish();
        glReadPixels(w/2-4,h/2-4,8,8,GL_RGB,GL_UNSIGNED_BYTE,fade_pixels[i]);
    }
    /* GPU regression: halfway is picture/gameplay compositing, not picture
       dimming to black. End frame must contain visible Home geometry. */
    unsigned visible=0;
    for(unsigned i=0;i<sizeof fade_pixels[0];i++){
        visible+=fade_pixels[2][i];
        double a=127./255;
        if(fabs(fade_pixels[1][i]-fade_pixels[0][i]*a-fade_pixels[2][i]*(1-a))>3)return 0;
    }
    if(visible<100)return 0;
    loading_clock=0;
    int x=home.x,z=home.z;unsigned tick=visual_tick;
    /* Normal simulation and movement continue; inventory remains blocked. */
    for(int i=0;i<16;i++){
        for(int j=0;j<4;j++){tr3_title_tick(TOMB_RING_BACK);tr3_home_test_input(TR3_FORWARD);}
        if(home_phase!=HOME_LOAD_FADE_OUT || loading_clock!=i*4)return 0;
        tr3_title_draw(w,h);glFinish();tr3_title_presented(4);
    }
    if(visual_tick!=tick+32 || (home.x==x && home.z==z))return 0;
    if(loading_picture || glIsTexture(picture))return 0;
    if(home_phase!=HOME_PLAY)return 0;
    tr3_title_tick(TOMB_RING_BACK);if(home_phase!=HOME_INVENTORY)return 0;
    for(int i=0;i<32;i++)tr3_title_tick(0);
    tr3_title_tick(TOMB_RING_BACK);for(int i=0;i<32;i++)tr3_title_tick(0);if(home_phase!=HOME_PLAY)return 0;
    tr3_title_draw(w,h);
    fprintf(stderr,"PASS TR3B transition: audio enabled, music stop, title/loading GPU crossfade, visible load, integer-alpha Home overlay, elapsed-time fade, live simulation/movement, inventory blocked only during overlay, texture release\n");
    return glGetError()==GL_NO_ERROR;
}

#include "tr3_controls_test.h"

#include "tr3_new_game_test.h"
