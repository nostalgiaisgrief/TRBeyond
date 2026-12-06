/* Home uses TR3 portal clipping and the original room/object drawing passes. */
#include "tr3_visibility.h"
#include "tr3_object_bounds.h"
#include "tr3_object_draw.h"
#include "tr3_home_hair.h"
#include "tr3_render_interpolation.h"
#include "tr3_home_hud.h"
#include "tr3_death.h"
static int home_death_ticks,home_death_requested;
static unsigned home_death_buttons;
static void home_death_frame(Tr3Home *at){
 if(at->health<=0 && !home_death_ticks){
  /* S_CDStop 48d4a0 on the first ordinary death tick. */
  if(music){SDL_DestroyAudioStream(music);music=NULL;}SDL_free(music_pcm);music_pcm=NULL;music_size=0;
 }
 const Tr3HomeItem *lara=at->level->lara>=0?tr3_home_item(at,(unsigned)at->level->lara):NULL;
 home_death_ticks=tr3_death_tick(home_death_ticks,at->health,at->y,tr3_death_height(start_level),lara && (lara->flags&0x100));
}
#include "tr3_home_effects.h"
#include "tr3_texture_animation.h"
static TombScreenRect home_bounds[1024];
static int home_outside;
static void home_menu_text(const char *text,int y,int colour){
    Tr3MenuGlyph glyphs[128];int n=tr3_menu_text_layout(text,320-tr3_menu_text_width(text)/2,y,glyphs);
    for(int i=0;i<n;i++){
        Tr3MenuGlyph g=glyphs[i];if(g.glyph<0 || g.glyph>=110)continue;
        const uint8_t *sp=level->sprites.data+(font_base+g.glyph)*16;
        double u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.,du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;
        glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);
        for(int shadow=1;shadow>=0;shadow--){
            glBegin(GL_QUADS);for(int k=0;k<4;k++){
                int right=k==1||k==2,bottom=k>=2;
                if(shadow)glColor3f(0,0,0);else home_text_colour(colour,bottom);
                glTexCoord2d(u+right*du,v+bottom*dv);glVertex2i(g.x+shadow+tr3_i16(sp+8+4*right),g.y+shadow+tr3_i16(sp+10+4*bottom));
            }glEnd();
        }
    }
}
/* Text backing 46b340 and twelve-line bevel 46b120, in 640x480 units. */
static void home_menu_line(int x,int y,int x2,int y2,unsigned colour){
    glColor3ub((colour>>16)&255,(colour>>8)&255,colour&255);
    glBegin(GL_QUADS);
    if(y==y2){glVertex2i(x,y);glVertex2i(x2+1,y);glVertex2i(x2+1,y+1);glVertex2i(x,y+1);}
    else{glVertex2i(x,y);glVertex2i(x+1,y);glVertex2i(x+1,y2+1);glVertex2i(x,y2+1);}
    glEnd();
}
static void home_menu_panel(int width,int height,int baseline){
    int x=318-width/2,y=baseline-15,w=width+4,h=height?height-2:16;
    glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glBegin(GL_QUADS);glColor4ub(0,63,255,80);glVertex2i(x,y);glVertex2i(x+w+1,y);
    glColor4ub(0,63,31,80);glVertex2i(x+w+1,y+h+1);glVertex2i(x,y+h+1);glEnd();
    glDisable(GL_BLEND);
    int lines[60];tr3_menu_border(x,y,w,h,lines);
    for(int i=0;i<12;i++){int *p=lines+5*i;home_menu_line(p[0],p[1],p[2],p[3],p[4]);}
    glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.1f);
}
static void sound_options_draw(void){
    home_menu_panel(180,85,208);
    home_menu_panel(176,0,210);
    home_menu_panel(168,0,240+25*sound_options.row);
    home_menu_text("Set Volumes",210,0);
    char value[16];snprintf(value,sizeof value,"| %2d",sound_options.music);home_menu_text(value,240,0);
    snprintf(value,sizeof value,"} %2d",sound_options.effects);home_menu_text(value,265,0);
}
static void detail_draw(void){
 int rows=detail_rows(),top=(480-42-26*rows)/2;
 home_menu_panel(460,42+26*rows,top+15);home_menu_panel(456,22,top+17);home_menu_text("Detail Levels",top+18,0);
 for(int row=0;row<rows;row++){
  int setting=detail_setting(row),y=top+46+26*row;const char *value="PC";char line[128];
  static const char *const resolutions[]={"Full","1024x768","800x600","640x480","512x240"};
  if(setting==0 && (tr3_sources[0] || tr3_sources[1] || tr3_sources[2] || tr3_sources[3]))value="Custom";
  if(setting==1)value=detail_resolution || detail_force43 || detail_framerate || !detail_filtering || detail_particles || detail_water || detail_ps1_effects?"Custom":"PC";
  else if(setting==2)value=resolutions[detail_resolution];
  else if(setting==3)value=detail_force43?"On":"Off";
  else if(setting==4)value=detail_framerate==1?"60":detail_framerate==2?"30":"Off";
  else if(setting==6)value=detail_filtering?"On":"Off";
  else if(setting==8)value=detail_water?"PS1":"PC";
  else if(setting==7)value="Original";
  else if(setting==12)value=detail_particles?"Scaled":"Native";
  else if(setting==14)value=detail_ps1_effects?"On":"Off";
  int source=detail_source_index(setting);if(source>=0)value=tr3_sources[source]?"PS1":"PC";
  if(row==detail_row)home_menu_panel(448,20,y);
  snprintf(line,sizeof line,"%s: %s",source>=0?tr3_source_labels[source]:setting==14?"PS1 Extra Effects":setting==12?"Particle Size":detail_option_labels[setting],value);c_text_at(110,y,line,detail_editable(setting)?0:2);
 }
}
static void home_records_draw(void){
    Tr3Course c;if(!tr3_home_course(&home,&c))return;
    /* Stopwatch requester 439ec0/439370: 18-pixel rows, seven-row view,
       bottom-relative heading -196 and first row -168 at 640x480. */
    home_menu_panel(296,166,282);home_menu_panel(292,0,284);
    home_menu_text("BEST TIMES",284,0);
    Tr3RecordRow rows[24];int count=tr3_course_records(&c,rows);
    for(int i=0;i<7 && record_scroll+i<count;i++)home_menu_text(rows[record_scroll+i].text,312+i*18,rows[record_scroll+i].colour);
}
static const char *home_inventory_name(int object){return inventory_label(start_level,object);}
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
#include "tr3_save_menu.h"
int tr3_home_failed(void){return home_phase==HOME_FAILED;}
static int home_simulation_active(void){
 return !save_screen && !c_paused && !sound_screen && !c_screen && !detail_screen && (home_phase==HOME_PLAY || home_phase==HOME_LOAD_FADE_OUT);
}
/* Evaluate the room draw pass once per simulation tick, not per interpolated frame. */
static void home_corpse_blood_tick(void){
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
            if(home_death_requested){clear_home_sound();home_phase=HOME_PASSPORT;passport_page=option_index=0;passport_pose=14;inventory_motion=inventory_use=menu_return_age=0;inventory_age=0;inventory_selected=1;inventory_select_age=inventory_turn=0;memset(inventory_spin,0,sizeof inventory_spin);c_block_all();return;}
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
/* Existing route fixtures are recorded as 60 Hz input samples, beginning
   on a simulation boundary. Keep that fixture adapter outside the host loop. */
static void tr3_home_test_input(unsigned keys){
 static unsigned actions;
 sound_held=((keys&TR3_LEFT)?4:0)|((keys&TR3_RIGHT)?8:0);
 if(!home_simulation_active()){actions=0;return;}
 actions|=keys&(32u|TR3_FLARE);
 home_render_enabled=0;
 if(home_test_half_tick^=1){unsigned input=keys|actions;actions=0;home_simulation_tick(input);}
}
static void visual_animate_textures(void){
    tr3_texture_animation(level,visual_tick,texture_map);
    if(hybrid_level)tr3_texture_animation(hybrid_level,visual_tick,hybrid_texture_map);
}
static void visual_item_light(unsigned id,int room,int x,int y,int z,int shade){
    visual_water=(level->rooms[room].flags&1) || (level->rooms[home_render_camera_room].flags&1);visual_mesh=1;
    if(shade>=0){tr3_static_light(x,y,z,shade,&visual_light);return;}
    if(id<1024){
        if(visual_cache_tick[id]!=visual_tick){tr3_object_light(level,room,x,y,z,visual_cache+id,visual_cached_light+id);visual_cache_tick[id]=visual_tick;}
        visual_light=visual_cached_light[id];
    }else tr3_object_light(level,room,x,y,z,NULL,&visual_light);
}
static void home_room_faces(const Tr3Room *r,Tr3Span faces,int count){
    int camera_water=(level->rooms[home_render_camera_room].flags&1)!=0;
    /* PS1 29ac4 -> 88b20: room CLUT follows the camera only.
       PC 424ff9 -> 48aac0/48ab20 also tints submerged rooms from above. */
    int water=detail_water?camera_water:((r->flags&1)!=0 || camera_water);
    for(unsigned i=0;i<faces.count;i++){
        const uint8_t *face=faces.data+i*2*(count+1);
        unsigned material=tr3_u16(face+2*count);
        set_water_texture((uint16_t)material,water);face_sides(material&32768);
        const Tr3HybridFace *hybrid=hybrid_water_face(r,count,i);
        if(hybrid)hybrid_water_bind(hybrid,camera_water);
        visual_face_begin(count,material,material&32768,0);
        for(int j=0;j<count;j++){
            const uint8_t *v=r->vertices.data+12*tr3_u16(face+2*j);
            unsigned colour=tr3_u16(v+10);
            int displacement=0,x=r->x+tr3_i16(v),y=tr3_i16(v+2),z=r->z+tr3_i16(v+4);
            colour=tr3_dynamic_room_colour(x,y,z,(int)colour);
            colour=(unsigned)tr3_surface(r->ambient2,tr3_u16(v+8),x,y,z,(int)(visual_tick*4),(int)colour,&displacement);
            double depth=-(visual_view[2]*x+visual_view[6]*y+visual_view[10]*z+visual_view[14]);
            visual_rgb((int)colour,water,(int)depth);
            if(hybrid)hybrid_water_uv(hybrid,j);else texcoord((uint16_t)material,j);
            double wx=x-displacement*visual_view[1],wy=y-displacement*visual_view[5],wz=z-displacement*visual_view[9];
            if(((r->flags&1)!=0)!=camera_water && tr3_i16(v+8)>=0 && depth>32){
                double focal=visual_height/(2*tan(80*PI/360)*.75);
                float screen=(float)(visual_width*.5+(visual_view[0]*wx+visual_view[4]*wy+visual_view[8]*wz+visual_view[12])*focal*visual_pixel_scale/depth);
                int phase=(((int)lrintf(screen)+(int)visual_tick*4)>>3)&31;
                double shift=((2*tr3_visual_sin(phase*2048))>>14)*depth/focal;
                wx-=shift*visual_view[1];wy-=shift*visual_view[5];wz-=shift*visual_view[9];
            }
            visual_face_vertex(j,wx,wy,wz);
        }
        visual_face_end();
    }
}
static void home_place(const uint8_t *p){
    glTranslated(tr3_i32(p),tr3_i32(p+4),tr3_i32(p+8));
    glRotated(tr3_i16(p+12)*360./65536.,0,1,0);
}
static int home_geometry_bounds(const uint8_t *frame,const int clip[4]){
    double model[16],projection[16];int32_t fixed[12];int16_t bounds[6];glGetDoublev(GL_MODELVIEW_MATRIX,model);glGetDoublev(GL_PROJECTION_MATRIX,projection);
    for(int row=0;row<3;row++)for(int col=0;col<4;col++)fixed[row*4+col]=(int32_t)llround(model[col*4+row]*16384*(row?-1:visual_pixel_scale));
    for(int j=0;j<6;j++)bounds[j]=tr3_i16(frame+2*j);
    return tr3_object_bounds(bounds,fixed,visual_width,visual_height,(int)(projection[5]*visual_height*.5),TR3_GEOMETRY_NEAR*16384,TR3_GEOMETRY_FAR*16384,home_outside,clip);
}
static void home_room(unsigned id){
    Tr3Room *r=level->rooms+id;
    home_room_faces(r,r->quads,4);home_room_faces(r,r->triangles,3);
    for(unsigned i=0;i<r->statics.count;i++){
        const uint8_t *p=r->statics.data+i*20;
        for(unsigned j=0;j<level->statics.count;j++){
            const uint8_t *m=level->statics.data+j*32;
            if(tr3_u32(m)!=tr3_u16(p+18))continue;
            if((tr3_u16(m+30)&2) && tr3_u16(m+4)<level->mesh_offsets.count){
                glPushMatrix();home_place(p);
                TombScreenRect rclip=home_bounds[id];int clip[]={rclip.left,visual_height-rclip.top,rclip.right,visual_height-rclip.bottom};
                if(home_geometry_bounds(m+6,clip)){visual_item_light(1024,(int)id,tr3_i32(p),tr3_i32(p+4),tr3_i32(p+8),tr3_u16(p+14));draw_mesh(tr3_u16(m+4));}
                glPopMatrix();visual_mesh=0;
            }
            break;
        }
    }
}
static void home_actor_shadow(const uint8_t *b,int size,int x,int y,int z,int yaw);
/* DrawAnimatingItem 4260c1/42645a, gun table entry 6: flash at joint 7.
   Its lifetime and random rotation advance only when this model is drawn. */
static void home_enemy_flash(unsigned joint){
    if(!pose_flash_item || !pose_flash_item->age || joint!=(pose_flash_item->object==64?2u:((pose_flash_item->object==56 || pose_flash_item->object==39) || pose_flash_item->object==61)?13u:7u))return;
    Tr3Hair rng={0};rng.random=*tr3_home_draw_random(&home);int value=tr3_hair_random(&rng);*tr3_home_draw_random(&home)=rng.random;
    int angle=(int16_t)((value<<14)+(value>>2)-4096),previous=visual_mesh;visual_mesh=3;
    glPushMatrix();if(pose_flash_item->object==64){glTranslated(tr3_home_security_barrel(&home)==5?-110:110,-30,-530);glRotated(32760*360./65536.,1,0,0);}else{glTranslated(0,((pose_flash_item->object==56 || pose_flash_item->object==39) || pose_flash_item->object==61)?192:300,((pose_flash_item->object==56 || pose_flash_item->object==39) || pose_flash_item->object==61)?40:56);glRotated(-16380*360./65536.,1,0,0);}glRotated(angle*360./65536.,0,0,1);
    glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT);home_gun_flash_sprite();const uint8_t *flash=tr3_model(level,301);if(flash)draw_mesh(tr3_u16(flash+6));glPopAttrib();glPopMatrix();visual_mesh=previous;pose_flash_item->age--;
}
static void home_room_items(unsigned id){
    for(unsigned i=0;i<tr3_home_item_count(&home);i++){
        const uint8_t *p=i<level->items.count?level->items.data+i*24:NULL;
        const Tr3HomeItem *item=tr3_home_item(&home,i);
        int object=item?item->object:tr3_u16(p);
        /* Minecart stores front track height here; Willard stores Lara's path index. */
        int room=item?(object!=17 && object!=49 && item->other_room>=0?item->other_room:item->room):tr3_u16(p+2);
        /* A crossing item may still occupy its previous visible room in the
           interpolated frame. Draw it once even when the new room is hidden. */
        int draw_room=room;Tr3RenderEntry *rendered=home_render_item_entry(i);
        if(rendered && rendered->pose.tick==home_render_tick && (unsigned)room<level->room_count && (home_bounds[room].right<=home_bounds[room].left || home_bounds[room].top<=home_bounds[room].bottom))draw_room=rendered->pose.previous_room;
        if((int)i==level->lara || draw_room!=(int)id || (item?(item->status==3 || (object==160 && item->status==2)):(tr3_u16(p+22)&0x100)!=0))continue;
        if(object>=66 && object<=68){Tr3LaserVertex vertices[231];int n=tr3_home_security_laser(&home,i,vertices);if(n){glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT|GL_LINE_BIT);glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);glDisable(GL_ALPHA_TEST);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);glLineWidth(1);for(int j=0;j<n;j++){if(vertices[j].start){if(j)glEnd();glBegin(GL_LINE_STRIP);}glColor3ubv(vertices[j].colour);glVertex3iv(vertices[j].position);}glEnd();glPopAttrib();}continue;}
        if(object==64 && item && item->status==2)continue;
        if(object==338 || object==339){home_fish_draw(i);continue;}
        if(object==371 && item){home_sophia_bolt_draw(item);continue;}
        if(!tr3_object_draws_mesh(object))continue;
        const uint8_t *m=tr3_model(level,(unsigned)object);
        if(m && tr3_i16(m+4)>0){
            int x=item?item->x:tr3_i32(p+4),y=item?item->y:tr3_i32(p+8),z=item?item->z:tr3_i32(p+12),yaw=item?item->yaw:tr3_i16(p+16);
            if(item && ((object==49 && !item->visual_active) || object==44 || object==45 || object==46 || object==42 || object==50 || object==58 || (object==57 && !item->visual_active) || ((object==56 || object==39) || object==61) || (object==51 || object==63) || (object==53 || (object==65 || object==60 || object==62)) || (object==22 || object==41) || object==23 || object==27 || object==20 || object==21 || object==26 || object==32 || object==35 || object==36 || object==34 || object==288 || object==40 || object==37 || object==287 || object==29 || object==70 || object==69 || object==28 || object==71 || (object==73 && !item->visual_active) || object==360 || object==361)){
                const uint8_t *a=level->animations.data+32*item->animation;int rate=a[4]?a[4]:1;
                const uint8_t *b=level->frames.data+tr3_u32(a)+((item->frame-tr3_i16(a+16))/rate)*a[5]*2;
                Tr3Home at=home;at.room=room;int floor=tr3_home_floor(&at,x,y,z);int shadow_point[]={x,y,z},shadow_yaw=yaw;home_render_origin(i,shadow_point,&shadow_yaw);
                if(floor!=-32512){glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT);home_actor_shadow(b,object==287?128:object==34?85:object==73?200:(object==44 || object==45 || object==46 || object==42 || object==50 || object==58 || object==57 || ((object==56 || object==39) || object==61) || (object==51 || object==63) || (object==53 || (object==65 || object==60 || object==62)) || (object==22 || object==41) || object==23 || object==27 || object==20 || object==21 || object==26 || object==32 || object==35 || object==36 || object==34 || object==288 || object==40 || object==37 || object==287 || object==29 || object==70 || object==69 || object==28 || object==71)?128:64,shadow_point[0],floor,shadow_point[2],shadow_yaw);glPopAttrib();}
            }
            visual_item_light(i,room,x,y,z,p?tr3_i16(p+18):-1);
            glPushMatrix();glTranslated(x,y+(object==14?32:object==19?128:0),z);glRotated(yaw*360./65536,0,1,0);
            if(item){glRotated(item->pitch*360./65536,1,0,0);glRotated(item->roll*360./65536,0,0,1);}
            home_render_item_pose(i,item,object,0);
            pose_flash_item=(object==64 || object==40 || object==37 || (object==51 || object==63) || ((object==56 || object==39) || object==61))?(Tr3HomeItem *)item:NULL;
            if(object==90){/* DrawDart 476a30: a 96-unit brown line, not its editor mesh. */
                glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT|GL_LINE_BIT);glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);glDisable(GL_BLEND);glColor3ub(120,60,20);glLineWidth(1);glBegin(GL_LINES);glVertex3i(0,0,0);glVertex3i(0,0,-96);glEnd();glPopAttrib();
            }else{home_render_entry=home_render_item_entry(i);draw_pose(object,object,item?item->animation:-1,item?item->frame:-1,object==291 && item?(unsigned)item->open:(object==49 || object==73 || object==36 || object==57) && item && item->visual_active?0:item && object>=101 && object<=104 && item->status==2?~(unsigned)item->item_flags[0]:object==101?1u:~0u);home_render_entry=NULL;}
            pose_flash_item=NULL;
            if(object==179 && item && (home_phase==HOME_PLAY || home_phase==HOME_LOAD_FADE_OUT)){
                double model[16];int32_t fixed[12];glGetDoublev(GL_MODELVIEW_MATRIX,model);
                for(int row=0;row<3;row++)for(int col=0;col<4;col++)fixed[row*4+col]=(int32_t)llround(model[col*4+row]*16384*(row?-1:visual_pixel_scale));
                const uint8_t *a=level->animations.data+32*item->animation;
                const uint8_t *frame=level->frames.data+tr3_u32(a);int16_t bounds[6];for(int j=0;j<6;j++)bounds[j]=tr3_i16(frame+2*j);
                int clip[]={0,0,visual_width,visual_height};int perspective=(int)(visual_height/(2*tan(80*PI/360)*.75));
                if(tr3_object_bounds(bounds,fixed,visual_width,visual_height,perspective,TR3_GEOMETRY_NEAR*16384,TR3_GEOMETRY_FAR*16384,home_outside,clip))home_flare_draw((int)i);
            }
            glPopMatrix();
            if((object==73 || object==49) && item)home_tony_draw(item);if(object==57 && item)home_sophia_draw(i,item);if(object==36 && item)home_puna_draw(i,item);
            visual_mesh=0;
        }
    }
}
/* S_PrintShadow 48a7b0: animation bounds form a flat eight-sided shadow. */
static void home_actor_shadow(const uint8_t *b,int size,int world_x,int floor,int world_z,int yaw){
    int x=(tr3_i16(b)+tr3_i16(b+2))/2,z=(tr3_i16(b+8)+tr3_i16(b+10))/2;
    int dx=(tr3_i16(b+2)-tr3_i16(b))*size/1024,dz=(tr3_i16(b+10)-tr3_i16(b+8))*size/1024;
    const int shape[8][2]={{-1,2},{1,2},{2,1},{2,-1},{1,-2},{-1,-2},{-2,-1},{-2,1}};
    glPushMatrix();glTranslated(world_x,floor-1,world_z);glRotated(yaw*360./65536.,0,1,0);
    glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glDisable(GL_CULL_FACE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);glColor4f(0,0,0,128.f/255);
    glBegin(GL_POLYGON);for(int i=0;i<8;i++)glVertex3i(x+shape[i][0]*dx,0,z+shape[i][1]*dz);glEnd();glPopMatrix();glDepthMask(GL_TRUE);glDisable(GL_BLEND);
}
static void home_shadow(void){
    const uint8_t *b=tr3_home_frame(&home);if(!b)return;
    int floor=tr3_home_floor(&home,home.x,home.y-381,home.z),point[]={home.x,home.y,home.z},yaw=home.yaw;home_render_origin(-1,point,&yaw);if(floor!=-32512)home_actor_shadow(b,160,point[0],floor,point[2],yaw);
}
/* 424db1: the horizon uses camera rotation with translation cleared. */
static void home_sky(void){
    const uint8_t *model=tr3_model(level,355);if(!model || !tr3_u16(model+4))return;
    unsigned animation=tr3_u16(model+16);if(animation>=level->animations.count)return;
    size_t offset=tr3_u32(level->animations.data+animation*32),bytes=(size_t)level->frames.count*2;
    if(offset>bytes || bytes-offset<20)return;
    /* 424de8 skips bounds AND root translation; only packed rotation is used. */
    const uint8_t *frame=level->frames.data+offset+18,*end=level->frames.data+bytes;
    TombScreenRect outside={visual_width,visual_height,0,0};int visible=0;
    for(unsigned i=0;i<level->room_count;i++)if(level->rooms[i].flags&8){
        TombScreenRect b=home_bounds[i];if(b.right<=b.left || b.top<=b.bottom)continue;
        if(!visible)outside=b;else{if(b.left<outside.left)outside.left=b.left;if(b.bottom<outside.bottom)outside.bottom=b.bottom;if(b.right>outside.right)outside.right=b.right;if(b.top>outside.top)outside.top=b.top;}visible=1;
    }
    if(!visible)return;
    glEnable(GL_SCISSOR_TEST);glScissor(outside.left,outside.bottom,outside.right-outside.left,outside.top-outside.bottom);
    glPushMatrix();double rotation[16];memcpy(rotation,visual_view,sizeof rotation);rotation[12]=rotation[13]=rotation[14]=0;glLoadMatrixd(rotation);
    glDisable(GL_DEPTH_TEST);visual_mesh=2;visual_sky_pass=1;visual_water=0;rotate_frame(&frame,end);draw_mesh(tr3_u16(model+6));visual_mesh=visual_sky_pass=0;glEnable(GL_DEPTH_TEST);glPopMatrix();
}
static void home_draw(int w,int h){
    if(w<1 || h<1)return;
    int full_w=w,full_h=h;detail_extent(full_w,full_h,&w,&h);
    home_render_prepare();
    visual_width=w;visual_height=h;visual_pixel_scale=(double)w*full_h/(h*(double)full_w);
    blend_count=0;
    visual_world_geometry=1;glDepthRange(.005,.995);
    visual_animate_textures();
    glViewport(0,0,w,h);glDisable(GL_SCISSOR_TEST);glClearColor(0,0,0,1);glDepthMask(GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);glDisable(GL_BLEND);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();
    double top=TR3_GEOMETRY_NEAR*tan(home_phase==HOME_CINEMATIC?cinematic_lens[0]*PI/65536:80*PI/360)*.75;
    glFrustum(-top*full_w/full_h,top*full_w/full_h,-top,top,TR3_GEOMETRY_NEAR,TR3_GEOMETRY_FAR);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    if(home_phase==HOME_CINEMATIC)glRotated(-cinematic_lens[1]*360./65536.,0,0,1);
    double dx=home_render_target[0]-home_render_eye[0],dy=home_render_target[1]-home_render_eye[1],dz=home_render_target[2]-home_render_eye[2];
    glRotated(atan2(dy,hypot(dx,dz))*180/PI,1,0,0);glScaled(1,-1,-1);
    glRotated(-atan2(dx,dz)*180/PI,0,1,0);glTranslated(-home_render_eye[0],-home_render_eye[1],-home_render_eye[2]);
    double matrix[16],eye[]={home_render_eye[0],home_render_eye[1],home_render_eye[2]};
    glGetDoublev(GL_MODELVIEW_MATRIX,matrix);
    memcpy(visual_view,matrix,sizeof visual_view);
    double focal=h*(TR3_GEOMETRY_NEAR*.5)/top;
    /* Portal scissor bounds must use the same non-square-pixel projection. */
    double portal_view[16];memcpy(portal_view,matrix,sizeof portal_view);
    for(int col=0;col<4;col++)portal_view[col*4]*=visual_pixel_scale;
    tr3_room_visibility(level,home_render_camera_room,eye,portal_view,w,h,focal,home_bounds);
    home_outside=0;
    for(unsigned i=0;i<level->room_count;i++)if((level->rooms[i].flags&8) && home_bounds[i].right>home_bounds[i].left && home_bounds[i].top>home_bounds[i].bottom){home_outside=1;break;}
    visual_far_outside=home_outside;home_sky();
    glEnable(GL_SCISSOR_TEST);
    for(unsigned i=0;i<level->room_count;i++){
        TombScreenRect r=home_bounds[i];
        if(r.right<=r.left || r.top<=r.bottom)continue;
        glScissor(r.left,r.bottom,r.right-r.left,r.top-r.bottom);home_room(i);
    }
    /* 425205 restores the full viewport before drawing room items. A model
       can extend outside its owning room's portal rectangle. */
    glDisable(GL_SCISSOR_TEST);
    for(unsigned i=0;i<level->room_count;i++){
        TombScreenRect r=home_bounds[i];
        if(r.right>r.left && r.top>r.bottom)home_room_items(i);
    }
    if(home_phase!=HOME_CINEMATIC)home_shadow();
    int torso[12];tr3_home_visual_joint(&home,7,0,torso);int lx=torso[3]>>14,ly=torso[7]>>14,lz=torso[11]>>14;
    int light_room=tr3_home_visual_room(&home,lx,ly,lz);if(light_room<0)light_room=home.room;
    visual_item_light((unsigned)level->lara,light_room,lx,ly,lz,-1);
    int gun[9],flare_pose[4];tr3_home_gun_pose(&home,0,gun);int flaring=tr3_home_flare_pose(&home,flare_pose);
    int rifle=tr3_home_gun_type(&home)>=4;
    const uint8_t *shotgun=tr3_model(level,tr3_home_gun_type(&home)==5?6:tr3_home_gun_type(&home)==8?9:tr3_home_gun_type(&home)==6?7:tr3_home_gun_type(&home)==7?8:3),*pistols=tr3_model(level,tr3_home_gun_type(&home)==2?4:tr3_home_gun_type(&home)==3?5:1),*skin=tr3_model(level,315);
    const uint8_t *flare_model=tr3_model(level,10);
    unsigned lara_mesh_mask=tr3_home_lara_mesh_mask(&home);
    int kayaking=tr3_home_kayak_paddle(&home) || tr3_home_minecart_pick(&home);const uint8_t *kayak_mesh=tr3_model(level,11);
    if(((gun[8] && pistols) || flaring || kayaking) && skin){
        for(int i=0;i<15;i++){
            if(!(lara_mesh_mask&(1u<<i)))continue;int joint[12];tr3_home_visual_joint(&home,i,0,joint);GLfloat matrix[16]={0};matrix[15]=1;
            for(int row=0;row<3;row++)for(int col=0;col<4;col++)matrix[col*4+row]=joint[row*4+col]/16384.f;
            int weapon=gun[8] && ((i==10 && (gun[7]&2)) || (i==13 && (gun[7]&1)) || (i==1 && !(gun[7]&1)) || (i==4 && !(gun[7]&2)));
            if(tr3_home_gun_type(&home)==2)weapon=gun[8] && ((i==10 && (gun[7]&2)) || (i==4 && !(gun[7]&2)));
            if(rifle)weapon=gun[8] && (i==1 || i==4);
            const uint8_t *mesh=kayaking && i==10 && kayak_mesh?kayak_mesh:rifle && i==10 && gun[7] && shotgun?shotgun:flaring && flare_pose[3] && i==13 && flare_model?flare_model:weapon?pistols:skin;
            home_render_lara_matrix(i,tr3_u16(mesh+6)+i,matrix);glPushMatrix();glMultMatrixf(matrix);draw_mesh(tr3_u16(mesh+6)+i);glPopMatrix();
        }
    }else{
        int animation=home.animation,frame=home.frame;tr3_home_hit_pose(&home,&animation,&frame);
        glPushMatrix();glTranslated(home.x,home.y,home.z);glRotated(home.yaw*360./65536.,0,1,0);glRotated(home.pitch*360./65536.,1,0,0);glRotated(home.roll*360./65536.,0,0,1);home_render_entry=home_render_item_entry(-1);draw_pose(0,315,animation,frame,lara_mesh_mask);home_render_entry=NULL;glPopMatrix();
    }
    /* DrawGunFlash 429a30: pistol offset (0,150,40), X=-16380,
       roll from the shared four-unit visual phase, mesh object 300. */
    int back[12],back_mesh=tr3_home_back_gun(&home,back);
    if(back_mesh){GLfloat matrix[16]={0};matrix[15]=1;for(int row=0;row<3;row++)for(int col=0;col<4;col++)matrix[col*4+row]=back[row*4+col]/16384.f;home_render_lara_matrix(15,back_mesh,matrix);glPushMatrix();glMultMatrixf(matrix);draw_mesh((unsigned)back_mesh);glPopMatrix();}
    int mp5_flash=tr3_home_gun_type(&home)==5;const uint8_t *flash=mp5_flash?tr3_model(level,301):rifle?NULL:tr3_model(level,300);
    for(int arm=0;flash && arm<2;arm++){
        int pose[9];tr3_home_gun_pose(&home,arm,pose);if(!pose[6])continue;
        int joint[12];tr3_home_visual_joint(&home,arm?10:13,0,joint);GLfloat matrix[16]={0};matrix[15]=1;
        for(int row=0;row<3;row++)for(int col=0;col<4;col++)matrix[col*4+row]=joint[row*4+col]/16384.f;
        home_render_lara_matrix(arm?10:13,-1,matrix);
        int previous_mesh=visual_mesh;visual_mesh=3;glPushMatrix();glMultMatrixf(matrix);glTranslated(0,mp5_flash?332:tr3_home_gun_type(&home)==2?215:150,mp5_flash?96:tr3_home_gun_type(&home)==2?65:tr3_home_gun_type(&home)==3?50:40);glRotated((mp5_flash?-15470:-16380)*360./65536.,1,0,0);if(mp5_flash){uint32_t *random=tr3_home_draw_random(&home);Tr3Hair rng={0};rng.random=*random;int roll=(tr3_hair_random(&rng)*2)&0x4000;roll+=(tr3_hair_random(&rng)&4095)+6144;*random=rng.random;glRotated(roll*360./65536.,0,0,1);}else glRotated(((visual_tick*4)&255)*360./256.,0,0,1);draw_mesh(tr3_u16(flash+6));if(mp5_flash)glTranslated(0,-65,0);home_gun_flash_sprite();glPopMatrix();visual_mesh=previous_mesh;
    }
    const Tr3GunShell *shells;const uint8_t *alive;int shell_count=tr3_home_gun_shells(&home,&shells,&alive);
    for(int i=0;i<shell_count;i++)if(alive[i] || (home_fx.active.linked[i] && (home_fx.object[i]==303 || home_fx.object[i]==306))){
        const Tr3GunShell *s=shells+i;if((unsigned)s->room>=level->room_count || home_bounds[s->room].right<=home_bounds[s->room].left)continue;
        int previous_mesh=visual_mesh;visual_mesh=2;glPushMatrix();glTranslated(s->x,s->y,s->z);glRotated(s->yaw*360./65536.,0,1,0);glRotated(s->pitch*360./65536.,1,0,0);glRotated(s->roll*360./65536.,0,0,1);const uint8_t *fx_model=s->object==306?tr3_model(level,306):NULL;draw_mesh(fx_model?tr3_u16(fx_model+6):(unsigned)s->frame);glPopMatrix();visual_mesh=previous_mesh;
    }
    if(lara_mesh_mask&(1u<<14))home_hair_draw();
    if(home_phase==HOME_PLAY || home_phase==HOME_LOAD_FADE_OUT)home_flare_draw(-1);
    if(tr3_home_electrocuted(&home)){glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);for(int layer=0;layer<2;layer++){int points[62][3],colour[62];tr3_home_sophia_electric(&home,layer,points,colour);const int lengths[]={12,12,4,12,12,4};int at=0;for(int i=0;i<6;i++){glBegin(GL_LINE_STRIP);for(int j=0;j<=lengths[i];j++,at++){glColor3ub(0,colour[at],colour[at]);glVertex3iv(points[at]);}glEnd();}}glPopAttrib();}
    home_effects_draw();
    visual_mesh=0;visual_blend_draw();glDepthMask(GL_TRUE);glDisable(GL_BLEND);
    visual_world_geometry=0;glDepthRange(0,1);
    if(home_phase>=HOME_INVENTORY){
        glClear(GL_DEPTH_BUFFER_BIT);glLoadIdentity();
        double open=inventory_age/32.,selected=inventory_select_age/16.;
        double camera_y=-1536+1280*open,radius=688*open;
        double pitch=atan2(-96-camera_y,598)-1024*2*PI/65536.;
        if((inventory_motion==1 || inventory_motion==2) && inventory_destination!=HOME_PLAY){pitch+=inventory_switch_direction*(1-open)*PI/4;}
        glRotated(pitch*180/PI,1,0,0);glScaled(-1,-1,1);glTranslated(0,-camera_y,-radius-598);
        double rotation=inventory_turn?inventory_direction*(24-inventory_turn)/24.:0;
        int entries[32];int items=home_phase==HOME_INVENTORY || home_phase==HOME_RECORDS || home_phase==HOME_KEYS;
        int count=items?home_inventory_list(home_phase==HOME_KEYS,entries):4;
        glRotated(-90-(count?360./count:0)*(option_index+rotation)+180*(1-open),0,1,0);
        for(int i=0;i<count;i++){
            const Tr3TitleItem *entry=items?home_inventory_items+entries[i]:tr3_title_items+i;
            double amount=inventory_selected && i==option_index?selected:0;
            glPushMatrix();glRotated(360.*i/count,0,1,0);glTranslated(radius,0,0);glRotated(90,0,1,0);
            glRotated(amount*entry->pt_select*360./65536.,1,0,0);
            glTranslated(0,amount*entry->ytrans,amount*entry->ztrans);
            glRotated(((1-amount)*inventory_spin[i]+amount*entry->y_select)*360./65536.,0,1,0);
            glRotated((entry->x_idle+amount*(entry->x_select-entry->x_idle))*360./65536.,1,0,0);
            if(home_phase!=HOME_PASSPORT || i!=0){
                int frame=-1;const uint8_t *m=tr3_model(level,entry->object);
                if(inventory_selected && i==option_index && inventory_use && m && tr3_u16(m+16)<level->animations.count)frame=tr3_u16(level->animations.data+32*tr3_u16(m+16)+16)+inventory_item_frame;
                draw_pose(entry->object,entry->object,-1,frame,~0u);
            }
            else{
                const uint8_t *m=tr3_model(level,145);
                if(m && tr3_u16(m+16)<level->animations.count){
                    const uint8_t *a=level->animations.data+32*tr3_u16(m+16);
                    draw_pose(145,145,-1,tr3_u16(a+16)+(int)(passport_pose*selected),59);
                }
            }
            glPopMatrix();
        }
        detail_present(w,h,full_w,full_h);
        if(font_base>=0 && (unsigned)font_base+110<=level->sprites.count){
            detail_ui_viewport(full_w,full_h);
            glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.1f);
            glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
            glColor3f(1,1,1);
            const char *name=(inventory_age<32 || inventory_turn || menu_return_age || inventory_motion || sound_screen || c_screen || detail_screen)?"":home_phase==HOME_RECORDS?"":items && count?home_inventory_name(home_inventory_items[entries[option_index]].object):home_phase==HOME_OPTIONS?title_names[option_index]:passport_page==0?"Load Game":passport_page==1?"Save Game":"Exit to Title";
            home_menu_text(name,420,0);
            if(items && count && inventory_age==32 && !inventory_turn && !inventory_motion && home_phase!=HOME_RECORDS){int object=home_inventory_items[entries[option_index]].object;if(object==203 || tr3_home_inventory_count(&home,object)>1){char quantity[24];snprintf(quantity,sizeof quantity,"%d",tr3_home_inventory_count(&home,object));home_menu_text(quantity,396,0);}}
            if(home_phase==HOME_RECORDS && !menu_return_age && inventory_select_age==16)home_records_draw();
            if(sound_screen && sound_age==16)sound_options_draw();
            if(c_screen && c_age==16)c_draw();
            if(detail_screen && detail_age==16)detail_draw();
            glViewport(0,0,full_w,full_h);
        }
    }else{
        detail_present(w,h,full_w,full_h);
        if(home_phase==HOME_PLAY || home_phase==HOME_LOAD_FADE_OUT)home_hud_draw(full_w,full_h);
    }
}
static int home_test_enter(void){
    for(int t=0;t<32;t++)tr3_title_tick(0);
    for(int t=0;t<24;t++)tr3_title_tick(t?0:TOMB_RING_RIGHT);
    tr3_title_tick(TOMB_RING_SELECT);
    for(int t=0;t<16;t++)tr3_title_tick(0);
    tr3_title_tick(TOMB_RING_SELECT);
    for(int t=0;t<48;t++)tr3_title_tick(0);
    for(int t=0;t<110 && home_phase!=HOME_PLAY;t++){
        tr3_title_draw(640,480);glFinish();tr3_title_presented(1);tr3_title_tick(0);
    }
    int ok=home_phase==HOME_PLAY && home.room==55 && home.x==26112 && home.z==20992 &&
           home.y==256 && home.yaw==16384 && home.frame==185;
    if(!ok)fprintf(stderr,"Home test entry: phase %d room %d xyz %d %d %d yaw %d frame %d\n",home_phase,home.room,home.x,home.y,home.z,home.yaw,home.frame);
    return ok;
}
int tr3_home_visual_test(int scene,int w,int h){
    if(!home_test_enter())return 0;
    if(scene==36){
        const int indices[]={29,48,51};
        size_t bytes=(size_t)w*h*3;unsigned char *pixels=malloc(bytes*2);
        if(!pixels)return 0;
        glPixelStorei(GL_PACK_ALIGNMENT,1);
        for(unsigned k=0;k<sizeof indices/sizeof *indices;k++){
            Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,indices[k]);
            if(!p || (p->object!=304 && p->object!=357)){free(pixels);return 0;}
            home.x=p->x;home.y=p->y;home.z=p->z;home.room=p->room;
            home.eye[0]=p->x+600;home.eye[1]=p->y-400;home.eye[2]=p->z+800;
            home.target[0]=p->x;home.target[1]=p->y-128;home.target[2]=p->z;home.camera_room=p->room;
            int status=p->status;
            home_draw(w,h);glFinish();glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels);
            p->status=3;
            home_draw(w,h);glFinish();glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels+bytes);
            p->status=status;
            if(memcmp(pixels,pixels+bytes,bytes)){
                fprintf(stderr,"Unexpected helper mesh visible: item %d object %d\n",indices[k],p->object);
                free(pixels);glPixelStorei(GL_PACK_ALIGNMENT,4);return 0;
            }
        }
        free(pixels);glPixelStorei(GL_PACK_ALIGNMENT,4);
        fprintf(stderr,"PASS TR3B helper visibility: front entrance and aquarium marker pixels match hidden-marker reference; item status retained\n");
        return glGetError()==GL_NO_ERROR;
    }
    if(scene==35){
        Tr3Home initial=home;
        for(int side=0;side<2;side++){
            home=initial;home.x=side?22426:20992;home.z=side?24064:25498;
            home.y=768;home.room=33;home.yaw=side?16384:0;home.water=4;
            int climbed=0;
            for(int tick=0;tick<110;tick++){
                tr3_home_test_input(TR3_FORWARD|TR3_ACTION);tr3_home_test_input(TR3_FORWARD|TR3_ACTION);
                climbed|=home.state==19;
                if(tick%4==0)tr3_title_draw(w,h);
            }
            if(!climbed || home.water || home.y!=0)return 0;
        }
        tr3_title_draw(w,h);
        fprintf(stderr,"PASS TR3B bath: both open rims climb out with Forward + Action, world and renderer active\n");
        return glGetError()==GL_NO_ERROR;
    }
    if(scene==33){
        /* Enter the real aquarium viewing-corridor trigger. The fish item is
           in another room; its normal controller must start the shoal. */
        home.x=32256;home.y=5120;home.z=42496;home.room=11;
        for(int tick=0;tick<32;tick++){tr3_home_test_input(0);tr3_home_test_input(0);}
        Tr3FishTriangle fish[24];if(tr3_home_fish(&home,55,fish)!=24)return 0;
        home.eye[0]=44544;home.eye[1]=3712;home.eye[2]=26500;home.target[0]=44544;home.target[1]=3800;home.target[2]=29000;home.camera_room=69;
        home_draw(w,h);if(glGetError()!=GL_NO_ERROR)return 0;
        fprintf(stderr,"TR3 aquarium: real floor trigger activated 24 fish; native textured triangles drawn\n");return 1;
    }
    if(scene==34){
        home_lara_burn(&home);int health=home.health;
        for(int tick=0;tick<8;tick++){tr3_home_test_input(0);tr3_home_test_input(0);}
        if(!home.burning || home.health!=health-56)return 0;
        home_draw(w,h);if(glGetError()!=GL_NO_ERROR)return 0;
        home.x=24064;home.y=4000;home.z=51712;home.room=14;
        for(int tick=0;tick<8;tick++){tr3_home_test_input(0);tr3_home_test_input(0);}
        if(home.burning)return 0;health=home.health;
        for(int tick=0;tick<8;tick++){tr3_home_test_input(0);tr3_home_test_input(0);}
        if(home.health!=health)return 0;
        fprintf(stderr,"TR3 burning: attached sparks drawn, eight damage ticks, real pool extinguished flames and stopped damage\n");return 1;
    }
    if(scene==32){
        /* Explicit fixture: a burning world flare. Exercise the actual draw
           entry point repeatedly without advancing gameplay. */
        Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,45);const uint8_t *m=tr3_model(level,179);if(!p || !m)return 0;
        p->object=179;p->room=home.room;p->other_room=-1;p->status=1;p->visual_active=1;
        p->x=home.x+512;p->y=home.y-256;p->z=home.z;p->yaw=p->pitch=p->roll=0;
        p->animation=tr3_u16(m+16);p->frame=tr3_u16(level->animations.data+32*p->animation+16);
        home.eye[0]=home.x-1024;home.eye[1]=home.y-256;home.eye[2]=home.z;
        home.target[0]=p->x;home.target[1]=p->y;home.target[2]=p->z;home.camera_room=home.room;
        uint32_t control=*tr3_home_sound_random(&home),seed=*tr3_home_draw_random(&home);
        for(int draws=0;draws<4;draws++){
            home_draw(w,h);uint32_t next=*tr3_home_draw_random(&home);if(next==seed || *tr3_home_sound_random(&home)!=control)return 0;seed=next;
        }
        p->room=14;home_draw(w,h);if(*tr3_home_draw_random(&home)!=seed)return 0;
        p->room=home.room;p->status=3;home_draw(w,h);if(*tr3_home_draw_random(&home)!=seed)return 0;
        p->status=1;p->x=home.x+50000;home_draw(w,h);if(*tr3_home_draw_random(&home)!=seed)return 0;
        fprintf(stderr,"TR3 flare drawing: repeated draws emit; hidden room, invisible item and far clip do not; control RNG unchanged\n");
        return glGetError()==GL_NO_ERROR;
    }
    if(scene==30){
        /* Exercise actual decoded MAIN.SFX PCM through SDL, without speakers. */
        if(!audio_initialized)audio_initialized=SDL_InitSubSystem(SDL_INIT_AUDIO);
        if(!audio_initialized || strcmp(SDL_GetCurrentAudioDriver(),"dummy"))return 0;
        play_audio=1;if(!load_home_effect(12))return 0;
        HomeSample *sample=home_effects[12].samples;
        SDL_AudioSpec format={SDL_AUDIO_F32,2,sample->format.freq};
        SDL_AudioStream *stream=SDL_CreateAudioStream(&format,&format);if(!stream)return 0;
        HomeVoice voice={0};voice.stream=stream;voice.sample=sample;voice.active=voice.loop=1;
        voice.pitch=65536;voice.gain_volume=18000;
        float got[512];int checks=0;
        for(int pan=-16384;pan<=16384;pan+=16384){
            SDL_ClearAudioStream(stream);voice.cursor=0;voice.pan=pan;home_voice_parameters(&voice);
            float gain=SDL_GetAudioStreamGain(stream);
            home_voice_pcm(&voice,stream,sizeof got,sizeof got);SDL_FlushAudioStream(stream);
            if(SDL_GetAudioStreamData(stream,got,sizeof got)!=sizeof got){SDL_DestroyAudioStream(stream);return 0;}
            for(int i=0;i<512;i++){
                float expected=sample->stereo[(i/2%sample->frames)*2+(i&1)]*(i&1?voice.right:voice.left)*gain;
                if(fabsf(got[i]-expected)>0.00001f){SDL_DestroyAudioStream(stream);return 0;}checks++;
            }
        }
        SDL_DestroyAudioStream(stream);clear_home_sound();
        int listener[3],angle;home_sound_listener(listener,&angle);
        /* Mode zero overlaps; mode two restarts; underwater camera rejects
           air-only requests, while flags 1 and 2 select the original paths. */
        for(int i=0;i<2;i++)play_home_effect_flags(6,home.room,listener[0],listener[1],listener[2],0);
        int voices=0;for(int i=0;i<32;i++)voices+=home_voices[i].active;if(voices!=2)return 0;
        clear_home_sound();
        for(int i=0;i<3;i++)play_home_effect_flags(8,home.room,listener[0],listener[1],listener[2],0);
        voices=0;for(int i=0;i<32;i++)voices+=home_voices[i].active;if(voices!=1)return 0;
        clear_home_sound();int camera_room=home.camera_room;home.camera_room=14;
        play_home_effect_flags(6,home.room,listener[0],listener[1],listener[2],0);
        for(int i=0;i<32;i++)if(home_voices[i].active)return 0;
        play_home_effect_flags(6,home.room,listener[0],listener[1],listener[2],1);
        play_home_effect_flags(6,home.room,listener[0],listener[1],listener[2],2);
        voices=0;for(int i=0;i<32;i++)voices+=home_voices[i].active;if(voices!=2)return 0;
        clear_home_sound();home.camera_room=camera_room;
        for(int n=0;n<40;n++){
            play_home_effect_flags(6,home.room,listener[0],listener[1],listener[2],0);
            for(int i=0;i<32;i++)if(home_voices[i].active)SDL_PauseAudioStreamDevice(home_voices[i].stream);
        }
        voices=0;for(int i=0;i<32;i++)voices+=home_voices[i].active;if(voices!=32)return 0;
        fprintf(stderr,"TR3 audio backend: %d stereo PCM samples matched; overlap/restart, medium flags and 32-voice allocation passed\n",checks);
        clear_home_sound();tr3_title_draw(w,h);return glGetError()==GL_NO_ERROR;
    }
    if(scene==29){
        /* Hidden regression fixture: dummy audio only, never desktop playback. */
        if(!audio_initialized)audio_initialized=SDL_InitSubSystem(SDL_INIT_AUDIO);
        if(!audio_initialized || strcmp(SDL_GetCurrentAudioDriver(),"dummy"))return 0;
        play_audio=1;
        play_home_effect_flags(12,home.room,home.x,home.y,home.z,0x2000004);
        home_sound_finish_scene();
        HomeVoice *v=NULL;for(int i=0;i<32;i++)if(home_voices[i].active && home_voices[i].sound==12)v=home_voices+i;
        if(!v || !v->loop)return 0;
        SDL_PauseAudioStreamDevice(v->stream);SDL_LockAudioStream(v->stream);SDL_ClearAudioStream(v->stream);
        home_voice_pcm(v,v->stream,800,800);unsigned cursor=v->cursor;
        int queued=SDL_GetAudioStreamQueued(v->stream);SDL_UnlockAudioStream(v->stream);
        for(int i=0;i<120;i++)play_home_effect_flags(12,home.room,home.x,home.y,home.z,0x2000004);
        if(SDL_GetAudioStreamQueued(v->stream)!=queued || v->cursor!=cursor)return 0;
        home_sound_finish_scene();home_sound_finish_scene();
        if(v->active || SDL_GetAudioStreamQueued(v->stream))return 0;
        home.x=24064;home.y=3500;home.z=51712;home.room=14;home.yaw=0;
        home.animation=34;home.state=home.goal=3;home.frame=tr3_i16(level->animations.data+32*34+16);
        home.gravity=1;home.fall=80;home.water=0;tr3_home_reset_camera(&home);
        for(int i=0;i<12 && home.water!=1;i++){tr3_home_test_input(0);tr3_home_test_input(0);}
        int splash=0;for(int i=0;i<4;i++)splash+=!!(home_splashes[i].flags&1);
        int sound=0;for(int i=0;i<32;i++)sound+=home_voices[i].sound==33 && home_voices[i].sample!=NULL;
        fprintf(stderr,"TR3 audio/water: 120 loop refreshes preserved cursor; stop cleared voice; water %d splashes %d sound voices %d\n",home.water,splash,sound);
        for(int i=0;i<4;i++){tr3_home_test_input(0);tr3_home_test_input(0);}
        tr3_title_draw(w,h);return home.water==1 && splash && sound && glGetError()==GL_NO_ERROR;
    }
    if(scene==28){
        home.x=56832;home.y=2560;home.z=26112;home.room=98;home.yaw=0;
        tr3_home_test_input(0);tr3_home_test_input(0);if(home_phase!=HOME_TITLE)return 0;
        for(int i=0;i<32;i++)tr3_title_tick(0);
        tr3_title_draw(w,h);fprintf(stderr,"TR3 Home exit trigger returned to title\n");return glGetError()==GL_NO_ERROR;
    }
    if(scene==27 || scene==31){
        if(scene==31){
            if(!audio_initialized)audio_initialized=SDL_InitSubSystem(SDL_INIT_AUDIO);
            if(!audio_initialized || strcmp(SDL_GetCurrentAudioDriver(),"dummy"))return 0;
            play_audio=1;
        }
        /* Hidden continuous walkthrough: input events only, no actor resets. */
        FILE *f=fopen("work/tr3-home-walkthrough-inputs.bin","rb");if(!f)return 0;
        const char *trace_path=SDL_getenv("TR3_HOME_TRACE");FILE *trace=trace_path?fopen(trace_path,"rb"):NULL;
        const char *record_path=SDL_getenv("TR3_HOME_RECORD");FILE *record=record_path?fopen(record_path,"wb"):NULL;
        unsigned keys;int ticks=0,held=0,held_ticks=0,trace_difference=0;
        while(fread(&keys,sizeof keys,1,f)==1){
            if((keys&0xff000000u)==0x83000000u){
                unsigned checks=keys&0xffffffu;const Tr3HomeItem *block=tr3_home_item(&home,43);
                if(((checks&1) && !tr3_home_item(&home,27)->open) || ((checks&2) && !tr3_home_item(&home,47)->open) ||
                   ((checks&4) && tr3_home_item(&home,62)->status<2) || ((checks&8) && !tr3_home_item(&home,12)->open) ||
                   ((checks&16) && (block->z!=31232 || block->active)) ||
                   ((checks&32) && (tr3_home_item(&home,74)->state!=0 || home.burning)) ||
                   ((checks&64) && (!tr3_home_item(&home,52)->open || tr3_home_item(&home,52)->timer<=0)) ||
                   ((checks&128) && home.room!=64) || ((checks&256) && (block->z!=28160 || block->active))){fprintf(stderr,"TR3 route objective %u failed\n",checks);fclose(f);if(trace)fclose(trace);if(record)fclose(record);return 0;}
                continue;
            }
            if((keys&0xff000000u)==0x81000000u){fprintf(stderr,"TR3 checkpoint %u tick %d actor %d %d %d %d %d %d %d\n",keys&0xffffffu,ticks,home.x,home.y,home.z,home.room,home.yaw,home.state,home.animation);continue;}
            if(keys==0x800000f1u){held=1;continue;}
            if(keys==0x800000f2u){if(held_ticks!=1800){fclose(f);if(trace)fclose(trace);if(record)fclose(record);return 0;}held=0;continue;}
            if(keys==0x800000e4u){
                /* Recorded public inventory choice, through the actual ring UI. */
                if(home_phase!=HOME_KEYS){fclose(f);if(trace)fclose(trace);if(record)fclose(record);return 0;}
                for(int i=0;i<32;i++)tr3_title_tick(0);
                tr3_title_tick(TOMB_RING_SELECT);
                if(home_phase!=HOME_PLAY){fclose(f);if(trace)fclose(trace);if(record)fclose(record);return 0;}
            }else{tr3_home_test_input(keys);tr3_home_test_input(keys);ticks++;if(home.health<=0){fprintf(stderr,"TR3 route died at tick %d\n",ticks);fclose(f);if(trace)fclose(trace);if(record)fclose(record);return 0;}}
            if(record){const Tr3HomeItem *butler=tr3_home_item(&home,53);int frame[]={home.x,home.y,home.z,home.room,home.yaw,home.state,home.animation,butler->x,butler->y,butler->z,butler->room};fwrite(frame,sizeof frame,1,record);}
            if(trace){int expected[11],actual[]={home.x,home.y,home.z,home.room,home.yaw,home.state,home.animation};
                if(fread(expected,sizeof expected,1,trace)==1 && !trace_difference && memcmp(expected,actual,sizeof actual)){
                    const Tr3HomeItem *butler=tr3_home_item(&home,53);trace_difference=ticks;
                    fprintf(stderr,"TR3 first trace difference tick %d keys %u expected %d %d %d %d %d %d %d actual %d %d %d %d %d %d %d; Winston expected %d %d %d %d actual %d %d %d %d\n",ticks,keys,expected[0],expected[1],expected[2],expected[3],expected[4],expected[5],expected[6],actual[0],actual[1],actual[2],actual[3],actual[4],actual[5],actual[6],expected[7],expected[8],expected[9],expected[10],butler->x,butler->y,butler->z,butler->room);
                }
            }
            if(held){const Tr3HomeItem *door=tr3_home_item(&home,68),*butler=tr3_home_item(&home,53);if(door->open || butler->room!=94){fprintf(stderr,"TR3 freezer hold failed tick %d room %d\n",ticks,butler->room);fclose(f);if(trace)fclose(trace);if(record)fclose(record);return 0;}held_ticks++;}
        }
        int ok=!ferror(f);fclose(f);if(trace)fclose(trace);if(record)fclose(record);
        fprintf(stderr,"TR3 continuous walkthrough: %d ticks, position %d %d %d room %d state %d\n",ticks,home.x,home.y,home.z,home.room,home.state);
        if(held_ticks)fprintf(stderr,"TR3 Winston remained in freezer for %d ticks\n",held_ticks);
        Tr3CourseSnapshot course;tr3_home_course(&home,&course);
        const Tr3HomeItem *freezer=tr3_home_item(&home,68),*winston=tr3_home_item(&home,53);
        fprintf(stderr,"TR3 walkthrough result: timer %d running %d lap %d best %u freezer %d Winston %d %d %d room %d\n",
            course.ticks,course.running,course.lap,course.records[1][0],freezer->open,winston->x,winston->y,winston->z,winston->room);
        tr3_title_draw(w,h);return ok && glGetError()==GL_NO_ERROR;
    }
    const int sites[][5]={{26112,256,20992,55,16384},{24064,3585,51712,14,0},{24064,4200,51712,14,0},{43520,2560,29184,50,16384},{15872,2560,27136,45,0},{15872,2048,52736,16,-32768}};
    if(scene<0 || scene>=27)return 0;
    int site=scene>=6?0:scene;
    home.x=sites[site][0];home.y=sites[site][1];home.z=sites[site][2];home.room=sites[site][3];home.yaw=sites[site][4];
    if(scene==10){home.x=28160;home.z=20992;home.yaw=-32768;}
    if(scene==11){home.x=27136;home.y=2560;home.z=23040;home.room=96;home.yaw=-32768;}
    if(scene==13){home.x=45056;home.y=2560;home.z=16896;home.room=1;home.yaw=16384;}
    if(scene==20){home.x=15872;home.y=512;home.z=20992;home.room=28;home.yaw=-32768;}
    if(scene==21){const Tr3HomeItem *p=tr3_home_item(&home,45);home.x=p->x;home.y=p->y;home.z=p->z;home.room=p->room;home.yaw=0;}
    if(scene==22){const Tr3HomeItem *p=tr3_home_item(&home,26);home.x=p->x+384;home.y=p->y;home.z=p->z;home.room=p->room;home.yaw=p->yaw;}
    if(scene==23){const Tr3HomeItem *p=tr3_home_item(&home,36);home.x=p->x;home.y=p->y;home.z=p->z-612;home.room=p->room;home.yaw=0;}
    if(scene==14){home.x=44544;home.y=2560;home.z=49314;home.room=0;home.yaw=0;tr3_home_test_input(TR3_ACTION);tr3_home_test_input(TR3_ACTION);}
    if(scene==15){home.x=33232;home.y=2560;home.z=27136;home.room=63;home.yaw=-16384;Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,53);if(!p || p->object!=360)return 0;p->active=p->status=1;}
    if(scene==16 || scene==17){home.x=54784;home.y=2688;home.z=18168;home.room=1;home.yaw=0;Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,3);if(!p || p->object!=361)return 0;p->active=p->status=1;if(scene==17)p->health=0;}
    if(scene==10 || scene==11){
        Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,scene==10?72:70);if(!p)return 0;
        p->active=1;p->flags=0x3e00;
    }
    tr3_home_reset_camera(&home);
    memset(&home_hair,0,sizeof home_hair);
    for(int i=0;i<(scene==20?150:90);i++){unsigned keys=scene==20?(i<2?0:i<22?TR3_JUMP|TR3_ACTION:TR3_ACTION|TR3_FORWARD):scene==2?TR3_JUMP:scene==5 && i<45?TR3_FORWARD:0;tr3_home_test_input(keys);tr3_home_test_input(keys);}
    if(scene>=21 && scene<=23){
        for(int i=0;i<(scene==21?100:scene==22?80:100);i++){unsigned keys=scene==23?(TR3_ACTION|(i>20?TR3_BACK:0)):TR3_ACTION;tr3_home_test_input(keys);tr3_home_test_input(keys);}
        if(scene==21){home.x=33232;home.y=2560;home.z=27136;home.room=63;home.yaw=-16384;tr3_home_reset_camera(&home);tr3_home_test_input(TR3_FLARE);tr3_home_test_input(0);for(int i=0;i<90;i++){tr3_home_test_input(0);tr3_home_test_input(0);}int pose[4];if(!tr3_home_flare_pose(&home,pose) || !pose[3])return 0;}
        if(scene==22 && home.state!=70)return 0;
        if(scene==23 && home.state!=37)return 0;
        fprintf(stderr,"TR3 object scene %d: state %d, animation %d, frame %d\n",scene,home.state,home.animation,home.frame);
    }
    if(scene==20){
        fprintf(stderr,"TR3 outdoor bars: traversal at %d %d %d, state %d\n",home.x,home.y,home.z,home.state);
        if(home.state!=76 || home.y!=-320 || home.z>=19968)return 0;
    }
    if(scene==5){Tr3CourseSnapshot c;if(!tr3_home_course(&home,&c) || !c.visible || c.ticks<=0)return 0;fprintf(stderr,"TR3 course trigger: timer %d, penalty %d\n",c.ticks,c.penalty);}
    if(scene==12){unsigned records[2][10];for(int k=0;k<2;k++)for(int i=0;i<10;i++)records[k][i]=(k+1)*1800+i*60;tr3_home_set_records(&home,records);}
    if(scene>=6 && (scene<10 || scene==12)){
        tr3_title_tick(TOMB_RING_BACK);for(int i=0;i<32;i++)tr3_title_tick(0);
        if(scene==7 || scene==12){tr3_title_tick(TOMB_RING_SELECT);for(int i=0;i<16;i++)tr3_title_tick(0);}
        if(scene>=8 && scene<10){tr3_title_tick(32);for(int i=0;i<48;i++)tr3_title_tick(0);tr3_title_tick(TOMB_RING_RIGHT);for(int i=0;i<24;i++)tr3_title_tick(0);}
    }
    if(scene==10 || scene==11){if(!tr3_dynamic_count)return 0;fprintf(stderr,"TR3 visual emitter: %u dynamic lights\n",tr3_dynamic_count);}
    if(scene==9){
        tr3_title_tick(TOMB_RING_RIGHT);for(int i=0;i<24;i++)tr3_title_tick(0);
        tr3_title_tick(TOMB_RING_SELECT);for(int i=0;i<16;i++)tr3_title_tick(0);
        if(!sound_screen)return 0;
        tr3_title_tick(TOMB_RING_LEFT);if(sound_options.music!=9)return 0;
        for(int i=0;i<10;i++)tr3_title_tick(0);
        tr3_title_tick(32);tr3_title_tick(TOMB_RING_LEFT);if(sound_options.effects!=9)return 0;
    }
    if(scene==12){for(int i=0;i<12;i++)tr3_title_tick(32);if(record_scroll!=12)return 0;}
    if(scene==13){
        /* Isolated render fixture: inject a destroyed target, not a weapon
           implementation. Exercise its normal world-controller update. */
        Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,4);if(!p || p->object!=30)return 0;
        const uint8_t *model=tr3_model(level,30);if(!model)return 0;
        p->animation=tr3_u16(model+16)+3;p->frame=tr3_i16(level->animations.data+32*p->animation+16);p->state=p->goal=3;p->pitch=0;
        p->active=p->status=1;p->health=-16384;p->item_flags[0]=1820;p->item_flags[1]=0;p->item_flags[2]=1;
        for(int i=0;i<3;i++){tr3_home_test_input(0);tr3_home_test_input(0);}
        if(p->pitch<=0)return 0;
        home.eye[0]=p->x-1300;home.eye[1]=p->y-900;home.eye[2]=p->z+1000;
        home.target[0]=p->x;home.target[1]=p->y-400;home.target[2]=p->z;home.camera_room=p->room;
        fprintf(stderr,"TR3 target fall: pitch %d, active %d\n",p->pitch,p->active);
    }
    if(scene==18 || scene==19){
        const Tr3HomeItem *pickup=tr3_home_item(&home,62);if(!pickup)return 0;
        home.x=pickup->x;home.y=pickup->y;home.z=pickup->z-100;home.room=pickup->room;home.yaw=0;
        home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;
        for(int i=0;i<100;i++){tr3_home_test_input(0x20000040);tr3_home_test_input(0x20000040);}
        if(scene==19){
            for(int i=0;i<100;i++){tr3_home_test_input(0);tr3_home_test_input(0);}
            const Tr3HomeItem *army=tr3_home_item(&home,3);
            if(home.state!=71 || home.y!=3328 || !army || !army->active || pickup->status!=2)return 0;
            home.eye[0]=home.x;home.eye[1]=home.y-300;home.eye[2]=home.z-700;home.target[0]=home.x;home.target[1]=home.y-220;home.target[2]=home.z+400;home.camera_room=home.room;
            fprintf(stderr,"TR3 low pickup: crouch retained, pickup hidden, army Winston activated\n");tr3_title_draw(w,h);return glGetError()==GL_NO_ERROR;
        }
        home.x=44544;home.y=2560;home.z=16896;home.room=85;home.yaw=16384;
        for(int i=0;i<45;i++){tr3_home_test_input(0);tr3_home_test_input(0);}tr3_home_test_input(32);tr3_home_test_input(32);
        for(int i=0;i<25;i++){tr3_home_test_input(0);tr3_home_test_input(0);}
        const Tr3HomeItem *target=tr3_home_item(&home,4);home.yaw=(int)(atan2(target->x-home.x,target->z-home.z)*32768/PI);tr3_home_reset_camera(&home);
        for(int i=0;i<2;i++){tr3_home_test_input(TR3_ACTION);tr3_home_test_input(TR3_ACTION);}
        int pose[9];if(tr3_home_gun_pose(&home,0,pose)!=4 || !pose[8])return 0;
        fprintf(stderr,"TR3 live shooting capture: target health %d, muzzle %d, particles and shells active\n",target->health,pose[6]);
    }
    if(scene==14){Tr3CourseSnapshot c;if(!tr3_home_course(&home,&c) || c.vehicle!=0)return 0;fprintf(stderr,"TR3 quad mounted: rider state %d animation %d frame %d\n",home.state,home.animation,home.frame);}
    if(scene==15){const Tr3HomeItem *p=tr3_home_item(&home,53);if(!p || (p->x==31232 && p->z==27136))return 0;fprintf(stderr,"TR3 Winston followed: %d %d room %d\n",p->x,p->z,p->room);
        home.eye[0]=p->x-1000;home.eye[1]=p->y-700;home.eye[2]=p->z-1000;home.target[0]=p->x;home.target[1]=p->y-400;home.target[2]=p->z;home.camera_room=p->room;}
    if(scene==16 || scene==17){const Tr3HomeItem *p=tr3_home_item(&home,3);if(!p || (scene==17 && p->state!=9 && p->state!=10 && p->state!=13))return 0;
        home.eye[0]=p->x-1000;home.eye[1]=p->y-700;home.eye[2]=p->z-1000;home.target[0]=p->x;home.target[1]=p->y-400;home.target[2]=p->z;home.camera_room=p->room;fprintf(stderr,"TR3 army Winston: state %d health %d\n",p->state,p->health);}
    if(scene>=24){
        /* Collect the real pickup through gameplay, then exercise the UI. */
        const Tr3HomeItem *p=tr3_home_item(&home,scene==26?45:54);
        home.x=p->x;home.y=p->y;home.z=p->z;home.room=p->room;home.yaw=p->yaw;
        home.state=home.goal=2;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.pitch=home.roll=home.turn=home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;
        for(int i=0;i<100;i++){tr3_home_test_input(TR3_ACTION);tr3_home_test_input(TR3_ACTION);}
        int object=scene==26?203:228;if(!tr3_home_inventory_count(&home,object)){fprintf(stderr,"Inventory fixture pickup failed: %d state %d hands %d water %d pos %d %d %d status %d\n",object,home.state,home.hands_busy,home.water,home.x,home.y,home.z,p->status);return 0;}
        if(scene!=26){
            p=tr3_home_item(&home,61);home.x=p->x;home.y=p->y;home.z=p->z+400;home.room=p->room;home.yaw=p->yaw;
            home.state=home.goal=2;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.pitch=home.roll=home.turn=home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;
            tr3_home_test_input(TR3_ACTION);tr3_home_test_input(TR3_ACTION);if(home_phase!=HOME_KEYS){fprintf(stderr,"Inventory fixture lock request failed: phase %d state %d position %d %d %d\n",home_phase,home.state,home.x,home.y,home.z);return 0;}
        }else tr3_title_tick(TOMB_RING_BACK);
        for(int i=0;i<32;i++)tr3_title_tick(0);
        if(scene==26){tr3_title_tick(TOMB_RING_LEFT);for(int i=0;i<24;i++)tr3_title_tick(0);if(option_index!=1)return 0;}
        if(scene==25 || scene==26){
            tr3_title_tick(TOMB_RING_SELECT);if(home_phase!=HOME_PLAY)return 0;
            for(int i=0;i<150;i++){tr3_home_test_input(0);tr3_home_test_input(0);}
            if(scene==25){p=tr3_home_item(&home,63);if(!p->open || tr3_home_inventory_count(&home,228))return 0;}
            else{if(tr3_home_inventory_count(&home,203)!=7)return 0;tr3_title_tick(TOMB_RING_BACK);for(int i=0;i<32;i++)tr3_title_tick(0);tr3_title_tick(TOMB_RING_LEFT);for(int i=0;i<24;i++)tr3_title_tick(0);}
        }
        fprintf(stderr,"TR3 inventory scene %d: real pickup, selection and count passed\n",scene);
    }
    tr3_title_draw(w,h);return glGetError()==GL_NO_ERROR;
}

typedef struct {unsigned keys;int ticks;} HomeInputSpan;
static uint32_t home_trace(const HomeInputSpan *route,unsigned count){
    uint32_t hash=2166136261u;
    for(unsigned i=0;i<count;i++){
        for(int t=0;t<route[i].ticks;t++){
            tr3_home_test_input(route[i].keys);tr3_home_test_input(route[i].keys);
            int state[]={home.x,home.y,home.z,home.room,home.yaw,home.turn,home.state,home.goal,
                home.animation,home.frame,home.eye[0],home.eye[1],home.eye[2],home.target[0],home.target[1],home.target[2]};
            for(unsigned j=0;j<sizeof state/sizeof *state;j++)hash=(hash^(uint32_t)state[j])*16777619u;
        }
    }
    return hash;
}
static void course_input(unsigned keys,int ticks,uint32_t *hash){
    for(int tick=0;tick<ticks;tick++){
        tr3_home_test_input(keys);tr3_home_test_input(keys);
        int values[]={home.x,home.y,home.z,home.yaw,home.room,home.state,home.goal,
                      home.animation,home.frame,home.speed,home.fall,home.gravity?8:0};
        for(unsigned j=0;j<sizeof values/sizeof *values;j++)*hash=(*hash^(uint32_t)values[j])*16777619u;
    }
}
/* Drive the same arrow-key inputs used to trace the route in tomb3.exe.
   The waypoints steer Lara. Only the regular game update moves her. */
static int course_waypoint(int x,int z,int run,uint32_t *hash){
    for(int t=0;t<600;t++){
        int dx=x-home.x,dz=z-home.z;
        if(hypot(dx,dz)<125){course_input(0,35,hash);return 1;}
        double error=atan2(dx,dz)*32768/PI-home.yaw;
        if(error>=32768)error-=65536;
        if(error< -32768)error+=65536;
        unsigned keys=fabs(error)>200?(error>0?TR3_RIGHT:TR3_LEFT):0;
        if(fabs(error)<=3500)keys|=TR3_FORWARD|(run?0:TR3_WALK);
        course_input(keys,1,hash);
    }
    return 0;
}
static int home_course_test(int w,int h){
    uint32_t hash=2166136261u;
    const HomeInputSpan bedroom[]={{0,2},{129,485},{0,48},{4,26},{0,48},{129,250},{0,40}};
    for(unsigned i=0;i<sizeof bedroom/sizeof *bedroom;i++)course_input(bedroom[i].keys,bedroom[i].ticks,&hash);
    const int route[][3]={
        /* Gallery, both flights of stairs, and the front entrance. */
        {30208,24064,0},{30208,29184,0},{31232,29184,0},{31232,25088,0},
        {38912,25088,0},{38912,29184,0},{45056,29184,0},
        /* Outside path around the house to the foot course start. */
        {46592,37376,1},{46592,44441,1},{46592,45516,0},{29184,45568,1},
        {29184,55808,1},{15872,55808,1},{15872,53760,0},{15872,52736,0}
    };
    for(unsigned i=0;i<sizeof route/sizeof *route;i++)
        if(!course_waypoint(route[i][0],route[i][1],route[i][2],&hash)){fprintf(stderr,"Course failed line %d at %d %d %d room %d state %d anim %d frame %d\n",__LINE__,home.x,home.y,home.z,home.room,home.state,home.animation,home.frame);return 0;}
    course_input(0,45,&hash);
    course_input(TR3_FORWARD|TR3_JUMP,12,&hash);course_input(TR3_ACTION,42,&hash);
    if(home.room!=16 || home.y!=2816 || home.z!=50656){fprintf(stderr,"Course failed line %d at %d %d %d room %d state %d anim %d frame %d\n",__LINE__,home.x,home.y,home.z,home.room,home.state,home.animation,home.frame);return 0;}
    course_input(0,45,&hash);course_input(TR3_RIGHT,40,&hash);course_input(0,45,&hash);
    course_input(TR3_FORWARD|TR3_ACTION,60,&hash);
    if(home.animation!=42 || home.frame!=640){fprintf(stderr,"Course failed line %d at %d %d %d room %d state %d anim %d frame %d\n",__LINE__,home.x,home.y,home.z,home.room,home.state,home.animation,home.frame);return 0;}
    course_input(0,100,&hash);
    if(!course_waypoint(15872,55500,0,&hash) || !course_waypoint(15872,54784,0,&hash)){fprintf(stderr,"Course failed line %d at %d %d %d room %d state %d anim %d frame %d\n",__LINE__,home.x,home.y,home.z,home.room,home.state,home.animation,home.frame);return 0;}
    course_input(0,45,&hash);course_input(TR3_FORWARD,40,&hash);
    course_input(TR3_FORWARD|TR3_JUMP,16,&hash);course_input(0,75,&hash);
    tr3_title_draw(w,h);
    return hash==0x08692ddfu && home.room==16 && home.y==2048 && home.z==50098 && home.state==2;
}
/* Expected traces from the original above-water driver and chase camera.
   Each case starts at the HOUSE.TR2 placement with fresh simulation state. */
static int home_jump_tests(void){
    /* Original 43e800 traces, including the velocity and gravity flag on the
       exact tick of takeoff, ledge contact, release and floor contact. */
    const struct {int x,y,z,room,yaw;} starts[]={
        {26112,256,20992,55,16384},{43520,2304,54260,0,-32768},
        {31232,768,27136,10,0},{31232,256,29184,9,0},{31732,1024,25088,10,-16384},
        {15872,2048,52325,16,-32768},{15872,2048,52736,16,-32768},{15872,2048,50075,16,0},
        {15872,2048,52325,16,0},{15872,2048,52325,16,16384},{15872,2048,52325,16,-16384},
        {41472,1663,53760,0,0},{41472,1663,53760,0,16384}
    };
    const struct {int start;HomeInputSpan route[6];uint32_t expected;} cases[]={
        {0,{{16,1},{0,75}},0xf09332ef},{0,{{17,12},{0,70}},0x14421ede},
        {0,{{1,24},{17,20},{1,48}},0xb82a6cff},{0,{{17,12},{64,50}},0xd9bd840e},
        {1,{{81,12},{64,50},{0,48}},0x14dc4dd1},{1,{{81,12},{64,50},{65,77},{0,20}},0x12095434},
        {1,{{17,12},{64,11},{0,1},{64,35}},0xc39352d4},{1,{{17,12},{65,10},{0,56}},0xd0aa5cd4},
        {0,{{20,15},{0,48}},0x3976dca2},{0,{{24,15},{0,48}},0x767a78ad},
        {0,{{18,15},{0,48}},0xfcfc9bef},
        /* Stacked main hall rooms: vertical return, forward landing on the
           upper stairs, upper landing, and a reach and release at the rail. */
        {2,{{16,1},{0,70}},0xf90caabf},{2,{{17,12},{0,75}},0x05e73cf3},
        {3,{{16,1},{0,70}},0xd6508787},{4,{{81,12},{64,50},{0,48}},0x769112cf},
        /* Standing takeoff from either lip, including walk-to-edge and reach. */
        {5,{{17,12},{0,75}},0x079e959c},{5,{{16,1},{1,12},{0,75}},0xd227db80},
        {6,{{129,65},{0,45},{17,12},{0,75}},0x90ee20d2},{5,{{17,12},{64,75}},0x6def0a48},
        {7,{{17,12},{0,75}},0x5cb45a9c},
        {6,{{1,27},{0,55}},0x8ae82df1},{8,{{2,6},{0,58}},0x36f77857},
        {8,{{130,40},{0,30}},0x8d1eef7e},{9,{{2048,60},{0,50}},0x7e95f3f2},
        {10,{{1024,60},{0,50}},0x2515f3f2},
        {0,{{TR3_ROLL,2},{0,55}},0xb7727531},{0,{{1,15},{TR3_ROLL,1},{0,50}},0x8092eb15},
        {0,{{TR3_CROUCH,30},{TR3_CROUCH|1,50},{0,58}},0x02be85f5},
        {0,{{TR3_CROUCH,32},{TR3_CROUCH|2,28},{TR3_CROUCH|8,38},{0,75}},0x72b800db},
        {0,{{1,25},{TR3_SPRINT|1,40},{1,35}},0xf3bbb3a1},
        {0,{{1,25},{TR3_SPRINT|1,45},{TR3_SPRINT|17,40},{0,60}},0xa3fd5174},
        {1,{{81,12},{64,45},{68,62},{72,40},{193,135},{0,150}},0x726ba2fc},
        {11,{{0,90}},0x1d1b3205},{12,{{0,90}},0x864021ec},
        {11,{{0,6},{TR3_JUMP,8},{0,65}},0xe148a428}
    };
    for(unsigned i=0;i<sizeof cases/sizeof *cases;i++){
        if(!tr3_home_init(&home,level))return 0;
        int start=cases[i].start;
        home.x=starts[start].x;home.y=starts[start].y;home.z=starts[start].z;
        home.room=starts[start].room;home.yaw=starts[start].yaw;
        uint32_t hash=2166136261u;
        for(unsigned j=0;j<sizeof cases[i].route/sizeof *cases[i].route;j++)for(int tick=0;tick<cases[i].route[j].ticks;tick++){
            tr3_home_step(&home,cases[i].route[j].keys);
            int values[]={home.x,home.y,home.z,home.room,home.yaw,home.turn,home.state,
                home.goal,home.animation,home.frame,home.speed,home.fall,home.gravity};
            for(unsigned k=0;k<sizeof values/sizeof *values;k++)hash=(hash^(uint32_t)values[k])*16777619u;
        }
        if(hash!=cases[i].expected){fprintf(stderr,"Home jump %u %08x expected %08x\n",i,hash,cases[i].expected);return 0;}
    }
    return 1;
}
/* PC LaraControl (44c6f0), sampled after collision and room resolution. */
static int home_traversal_tests(void){
    static const struct {
        int x,y,z,room,yaw,state,animation,water,pitch;
        HomeInputSpan inputs[7];
        uint32_t expected;
    } routes[]={
        /* Indoor gym frame: automatic Action jump, all three sections,
           manual jump then grab, backward edge catches and low steps.
           Original 44c6f0 traces: tests/tr3_reported_moves_reference.py. */
        {15872,2560,22638,45,-32768,2,11,0,0,{{65,250},{64,50}},0x276da7feu},
        {15872,2560,22828,45,-32768,2,11,0,0,{{65,90},{64,30},{65,180}},0x9c359938u},
        {14848,2560,22638,45,-32768,2,11,0,0,{{65,180},{64,30}},0x6deea475u},
        {16896,2560,22638,45,-32768,2,11,0,0,{{65,180},{64,30}},0x90768475u},
        {15872,2560,22638,45,-32768,2,11,0,0,{{16,15},{65,40},{64,60}},0x46c2a384u},
        {15872,2560,22638,45,-32768,2,11,0,0,{{16,1},{64,50},{65,220}},0xa46b5b35u},
        {16485,0,26112,27,16384,2,11,0,0,{{2,1},{64,80}},0x3b3f7ad5u},
        {14235,2560,34304,5,-16384,2,11,0,0,{{2,1},{64,80}},0x38c5b117u},
        {14235,2560,27136,45,-16384,2,11,0,0,{{130,60}},0x2a96ca52u},
        {17509,2560,27136,45,16384,2,11,0,0,{{130,60}},0x542414d6u},
        {31232,768,26725,10,0,2,11,0,0,{{130,60}},0xf9fa954au},
        /* Swan dive into the pool, dive onto land, a low ledge catch,
           a four-click block pull-up and a three-click vault. */
        {24064,3328,48640,13,0,2,11,0,0,{{17,13},{129,60},{0,30}},0x15be77a8u},
        {15872,2048,52325,16,-32768,2,11,0,0,{{17,13},{129,55},{0,25}},0xe3a25258u},
        {30827,1024,25088,9,-16384,2,11,0,0,{{65,98}},0x351e5571u},
        {14443,3584,34304,5,-16384,2,11,0,0,{{65,138}},0x3d6794dau},
        {15872,2816,51210,16,0,2,11,0,0,{{65,95}},0xeae7602fu},
        {24064,3800,51712,14,0,2,11,0,0,{{0,25},{16,40},{17,20},{20,20},{0,80}},0x35451a9du},
        {25490,-1536,37376,7,16384,2,11,0,0,{{65,225},{64,30},{66,70},{0,20}},0x2175068fu},
        {14848,3584,33902,5,-32768,2,11,0,0,{{65,190},{64,30},{66,90},{0,25}},0xfcb7e1b6u},
        {27136,0,39424,106,-32768,2,11,0,0,{{0,2},{80,90},{65,60},{68,25},{1088,45},{0,12}},0xdf342d35u},
        {24064,3585,51712,14,0,33,114,2,0,{{0,2},{1,50},{0,32},{16,30}},0x176a1196u},
        {24064,3585,49500,14,-32768,33,110,2,0,{{65,160}},0xf1a6950bu},
        {24064,3790,51712,14,-32768,17,86,1,10000,{{18,80},{0,10}},0x1fab63dbu},
        {14848,3584,33902,5,-32768,2,11,0,0,{{65,175},{64,80},{68,45},{72,55},{80,50},{0,75}},0xabd452ceu},
        {25490,-1536,37376,7,16384,2,11,0,0,{{65,520},{64,40},{68,58},{72,67},{80,50},{0,75}},0x548026e6u},
        {14848,3584,33902,5,-32768,2,11,0,0,{{65,930},{0,30}},0xb527288fu},
        {24064,4750,51712,14,16384,13,108,1,5000,{{4096,2},{0,65},{16,25}},0xf73bb7ceu},
        {24064,3585,51712,14,0,33,110,2,0,{{1024,36},{0,32},{2048,42},{8,20},{0,16}},0xe085eaabu},
        {27136,0,39424,106,-32768,2,11,0,0,{{0,2},{80,90},{68,55},{72,90},{2112,20},{64,40},{0,36}},0xd508a773u},
    };
    for(unsigned i=0;i<sizeof routes/sizeof *routes;i++){
        if(!tr3_home_init(&home,level))return 0;
        home.x=routes[i].x;home.y=routes[i].y;home.z=routes[i].z;
        home.room=routes[i].room;home.yaw=routes[i].yaw;home.pitch=routes[i].pitch;
        home.state=home.goal=routes[i].state;home.water=routes[i].water;
        home.animation=routes[i].animation;home.frame=tr3_u16(level->animations.data+32*home.animation+16);
        uint32_t hash=2166136261u;
        for(unsigned j=0;j<7;j++)for(int t=0;t<routes[i].inputs[j].ticks;t++){
            tr3_home_step(&home,routes[i].inputs[j].keys);
            const int v[]={home.x,home.y,home.z,home.room,home.yaw,home.state,home.goal,
                           home.animation,home.frame,home.fall,home.pitch,home.water};
            for(unsigned k=0;k<sizeof v/sizeof *v;k++)hash=(hash^(uint32_t)v[k])*16777619u;
        }
        if(hash!=routes[i].expected){fprintf(stderr,"Home route %u %08x expected %08x\n",i,hash,routes[i].expected);return 0;}
    }
    return 1;
}
static int home_ground_tests(void){
    const struct {unsigned keys;uint32_t expected;} steps[]={
        {TR3_BACK,0x21dbab76u},{TR3_BACK|TR3_WALK,0x3759faecu},
        {TR3_LEFT|TR3_WALK,0xd591cdb5u},{TR3_RIGHT|TR3_WALK,0x32cc9be6u},
        {TR3_BACK|TR3_WALK|TR3_LEFT,0x13bbe339u},{TR3_BACK|TR3_WALK|TR3_RIGHT,0x22fbe1aeu}
    };
    for(unsigned i=0;i<sizeof steps/sizeof *steps;i++){
        if(!tr3_home_init(&home,level))return 0;
        HomeInputSpan route[]={{0,2},{TR3_FORWARD,65},{0,40},{steps[i].keys,30},{0,40}};
        if(home_trace(route,sizeof route/sizeof *route)!=steps[i].expected)return 0;
    }
    const HomeInputSpan gait[]={{0,2},{129,35},{1,33},{129,45},{130,40},{0,40}};
    const HomeInputSpan walk_wall[]={{0,2},{129,700},{0,45}};
    const HomeInputSpan run_wall[]={{0,2},{1,240},{0,45}};
    return tr3_home_init(&home,level) && home_trace(gait,6)==0x95711680u &&
        tr3_home_init(&home,level) && home_trace(walk_wall,3)==0xb53c2a46u &&
        tr3_home_init(&home,level) && home_trace(run_wall,3)==0x6718dec7u && home_jump_tests() && home_traversal_tests();
}
/* Full tick hashes independently generated by the owned executable. These
   cases exercise oblique walls, side correction, slopes, backward stops and
   wall-hit recovery rather than only straight approaches to a wall. */
static int home_collision_tests(void){
    const struct {int x,y,z,room,yaw;HomeInputSpan inputs[5];uint32_t hash;} routes[]={
        {44687,2232,55446,0,13106, {{0,2},{5,30},{137,30},{8,30},{9,30}},0x84507f45u},
        {54877,2560,13458,1,17190, {{0,2},{137,30},{5,30},{5,30},{5,30}},0x50e7a95eu},
        {35610,2560,13992,2,29555, {{0,2},{8,30},{2048,30},{129,30},{1024,30}},0xffe7c44cu},
        {12507,2560,18452,3,-9349, {{0,2},{133,30},{2048,30},{2048,30},{8,30}},0x90ab7ca7u},
        {32315,2560,45605,4,5641, {{0,2},{5,30},{137,30},{4,30},{9,30}},0xc7d6ae9fu},
        {30338,0,30006,9,14983, {{0,2},{4,30},{1,30},{9,30},{5,30}},0x6a3fc4c4u},
        {32548,4352,39348,11,26486, {{0,2},{5,30},{130,30},{130,30},{1,30}},0x2224c3c7u},
        {26252,256,24399,60,-12268, {{0,2},{130,30},{130,30},{9,30},{2048,30}},0x1df21942u},
        {22720,2560,25206,79,26554, {{0,2},{1,30},{1024,30},{9,30},{8,30}},0xbb88e446u},
        {60946,3584,55930,93,24810, {{0,2},{1,30},{5,30},{2,30},{2048,30}},0x62f6e1acu},
        {31893,0,18450,97,-26137, {{0,2},{137,30},{1024,30},{8,30},{2,30}},0xfa934dbau},
        {24770,-1536,37018,102,-10048, {{0,2},{9,30},{9,30},{2048,30},{2048,30}},0xf401881fu},
    };
    for(unsigned i=0;i<sizeof routes/sizeof *routes;i++){
        if(!tr3_home_init(&home,level))return 0;
        home.x=routes[i].x;home.y=routes[i].y;home.z=routes[i].z;home.room=routes[i].room;home.yaw=routes[i].yaw;
        uint32_t hash=2166136261u;
        for(unsigned j=0;j<5;j++)for(int t=0;t<routes[i].inputs[j].ticks;t++){
            tr3_home_step(&home,routes[i].inputs[j].keys);
            const int values[]={home.x,home.y,home.z,home.room,home.yaw,home.state,home.goal,home.animation,home.frame,home.speed,home.fall,home.gravity*8};
            for(unsigned k=0;k<sizeof values/sizeof *values;k++)hash=(hash^(uint32_t)values[k])*16777619u;
        }
        if(hash!=routes[i].hash){fprintf(stderr,"Ground collision route %u: %08x expected %08x\n",i,hash,routes[i].hash);return 0;}
    }
    fprintf(stderr,"TR3 grounded collision: 12 original-executable routes passed\n");
    return 1;
}
/* Original full-controller traces from tests/tr3_jump_collision_reference.py. */
static int home_angled_jump_tests(void){
    const struct {int x,y,z,room,yaw;uint32_t hash;} routes[]={
        {29184,256,22952,55,-8192,0x402eab37u},
        {29184,256,22952,55,8192,0xd277495eu},
        {29184,256,20056,55,24576,0x5fbadc1au},
        {29184,256,20056,55,-24576,0x45edac38u},
        {15872,2816,31144,45,-8192,0x4a005e6fu},
        {15872,2816,31144,45,8192,0xe81bb914u},
        {15872,2560,23128,45,24576,0x6778cc3au},
        {15872,2560,23128,45,-24576,0x9c500319u},
        {35840,0,35240,9,-8192,0xe3df483eu},
        {35840,0,35240,9,8192,0x61293575u},
        {35840,0,24152,9,24576,0xcb6bc0eau},
        {35840,0,24152,9,-24576,0xa75b396au},
        {36352,2048,34216,10,-8192,0x8c0f4504u},
        {36352,2048,34216,10,8192,0xb99707f0u},
        {36352,2048,25176,10,24576,0xbe9ae875u},
        {36352,2048,25176,10,-24576,0x7146017cu},
        {15872,2560,55720,16,-8192,0x861b96c2u},
        {15872,2560,55720,16,8192,0xad20d3c1u},
        {15872,2048,49752,16,24576,0x1d21c9f8u},
        {15872,2048,49752,16,-24576,0x5a893f64u},
        {37376,2304,34216,63,-8192,0x930e5d97u},
        {37376,2304,34216,63,8192,0xae274ac3u},
        {37376,2304,25176,63,24576,0x563f052au},
        {37376,2304,25176,63,-24576,0xf83e26f4u},
        {22528,2560,29096,79,-8192,0x2496c876u},
        {22528,2560,29096,79,8192,0xa50c467du},
        {22528,2560,25176,79,24576,0xea1775eau},
        {22528,2560,25176,79,-24576,0xe3dc70dbu},
    };
    const HomeInputSpan inputs[]={{0,2},{17,20},{1,60},{0,20}};
    for(unsigned i=0;i<sizeof routes/sizeof *routes;i++){
        if(!tr3_home_init(&home,level))return 0;
        home.x=routes[i].x;home.y=routes[i].y;home.z=routes[i].z;home.room=routes[i].room;home.yaw=routes[i].yaw;
        uint32_t hash=2166136261u;
        for(unsigned j=0;j<4;j++)for(int t=0;t<inputs[j].ticks;t++){
            tr3_home_step(&home,inputs[j].keys);
            const int values[]={home.x,home.y,home.z,home.room,home.yaw,home.state,home.goal,home.animation,home.frame,home.speed,home.fall,home.gravity*8};
            for(unsigned k=0;k<sizeof values/sizeof *values;k++)hash=(hash^(uint32_t)values[k])*16777619u;
        }
        if(hash!=routes[i].hash){fprintf(stderr,"Angled jump route %u: %08x expected %08x\n",i,hash,routes[i].hash);return 0;}
    }
    fprintf(stderr,"TR3 angled jumps: 28 original-executable routes passed\n");
    return 1;
}
static int home_control_sound_tests(void){
    if(!tr3_home_init(&home,level))return 0;
    int x=home.x,z=home.z,yaw=home.yaw;
    /* The first controller tick establishes the look-permitted flag. */
    tr3_home_step(&home,0);
    for(int i=0;i<40;i++)tr3_home_step(&home,TR3_LOOK|TR3_FORWARD|TR3_LEFT);
    if(home.x!=x || home.z!=z || home.yaw!=yaw || home.head_yaw!=-8008 || home.head_pitch!=-6552){fprintf(stderr,"Home look limits %d %d state %d anim %d water %d\n",home.head_yaw,home.head_pitch,home.state,home.animation,home.water);return 0;}
    for(int i=0;i<70;i++)tr3_home_step(&home,0);
    if(home.head_yaw || home.head_pitch || home.torso_yaw || home.torso_pitch)return 0;
    if(!tr3_home_init(&home,level))return 0;
    home.x=15872;home.y=2816;home.z=31000;home.room=45;home.yaw=0;
    for(int i=0;i<40;i++)tr3_home_step(&home,TR3_CROUCH);
    for(int i=0;i<100;i++)tr3_home_step(&home,TR3_CROUCH|TR3_FORWARD);
    if(home.z!=31543 || home.state!=80){fprintf(stderr,"Home crawl route z %d state %d\n",home.z,home.state);return 0;}
    int loaded=load_movement_effects();if(!loaded){fprintf(stderr,"Home movement sound loading failed\n");return 0;}
    SDL_AudioSpec output={SDL_AUDIO_F32,2,48000};
    for(unsigned id=0;id<370;id++)for(unsigned j=0;j<home_effects[id].count;j++){
        HomeSample *sample=home_effects[id].samples+j;
        SDL_AudioStream *stream=SDL_CreateAudioStream(&sample->format,&output);if(!stream)return 0;
        int ok=SDL_PutAudioStreamData(stream,sample->pcm,(int)sample->bytes) && SDL_FlushAudioStream(stream) && SDL_GetAudioStreamAvailable(stream)>0;
        SDL_DestroyAudioStream(stream);if(!ok)return 0;
    }
    fprintf(stderr,"TR3 controls: Look limits/release and crawl-wall route passed; %u animation sound banks loaded\n",loaded);
    return 1;
}
static int home_button_tests(int w,int h){
    const unsigned effects[]={25,38,63,64,126,269,278,297,319,320};
    for(unsigned i=0;i<sizeof effects/sizeof *effects;i++)
        if(tr3_i16(level->sound_map+2*effects[i])>=0 && !load_home_effect(effects[i]))return 0;
    const int pairs[][2]={{40,39},{13,12},{28,27},{46,27},{69,68},{84,81},{96,81},{79,52}};
    for(unsigned i=0;i<sizeof pairs/sizeof *pairs;i++){
        if(!tr3_home_init(&home,level) || !tr3_home_enable_world(&home))return 0;
        const Tr3HomeItem *p=tr3_home_item(&home,(unsigned)pairs[i][0]);
        double angle=p->yaw*PI/32768;
        home.x=p->x+(int)lround(sin(angle)*362);home.y=p->y;home.z=p->z+(int)lround(cos(angle)*362);home.room=p->room;home.yaw=p->yaw;
        for(int t=0;t<120;t++){
            tr3_home_step(&home,t<3?TR3_ACTION:0);home_audio_step();
            if(t==20 || t==80)tr3_title_draw(w,h);
        }
        if(home.state!=2 || home.hands_busy || !tr3_home_item(&home,(unsigned)pairs[i][1])->open){fprintf(stderr,"Home button %d failed\n",pairs[i][0]);return 0;}
    }
    /* Same running inputs stop at the shut front door and cross its portal
       after pressing the indoor button. No collision bypass is used. */
    for(int opened=0;opened<2;opened++){
        if(!tr3_home_init(&home,level) || !tr3_home_enable_world(&home))return 0;
        if(opened){
            home.x=41764;home.y=2560;home.z=28160;home.room=63;home.yaw=16384;
            for(int t=0;t<120;t++)tr3_home_step(&home,t<3?TR3_ACTION:0);
        }
        home.x=40500;home.y=2560;home.z=29184;home.yaw=16384;home.room=63;
        for(int t=0;t<70;t++)tr3_home_step(&home,TR3_FORWARD);
        if(home.room!=(opened?50:63) || home.x!=(opened?43621:41883)){fprintf(stderr,"Front door crossing %d: %d %d\n",opened,home.room,home.x);return 0;}
    }
    tr3_title_draw(w,h);
    fprintf(stderr,"TR3 buttons: eight press/door routes and closed/open front-door crossing passed\n");
    return glGetError()==GL_NO_ERROR;
}
int tr3_home_route_test(int w,int h){
    if(!home_test_enter())return 0;
    /* Static movement oracle fixtures intentionally exclude dynamic objects. */
    if(!tr3_home_init(&home,level))return 0;
    /* Local left-foot origins returned by tomb3.exe 443360 on the middle
       tick of the first keyframe interval in each animation. */
    const int foot[][4]={{1,-20,-70,115},{6,-114,-58,-67},{73,-86,-64,-23},
                         {77,-30,-105,-255},{82,-84,-119,-26},{96,6,-277,-411}};
    glMatrixMode(GL_MODELVIEW);
    for(unsigned i=0;i<sizeof foot/sizeof *foot;i++){
        const uint8_t *a=level->animations.data+32*foot[i][0];
        JointMatrix joints[LARA_JOINTS];
        lara_pose_between(tr3_model(level,0),level->frames.data+tr3_u32(a),2*a[5],1.f/a[4],joints);
        for(int axis=0;axis<3;axis++)
            if(fabs(joints[3][12+axis]-foot[i][axis+1])>1.1){fprintf(stderr,"Home foot pose %d axis %d measured %.2f expected %d\n",foot[i][0],axis,joints[3][12+axis],foot[i][axis+1]);return 0;}
    }
    /* Hand joint origins at displayed intermediate dive and climb frames. */
    const int hand[][5]={{158,3,-221,-621,176},{97,15,-91,-705,65},
                          {42,23,-88,-827,93},{50,11,-114,-717,182}};
    for(unsigned i=0;i<sizeof hand/sizeof *hand;i++){
        const uint8_t *a=level->animations.data+32*hand[i][0];
        size_t stride=2u*a[5];
        const uint8_t *frame=level->frames.data+tr3_u32(a)+stride*(hand[i][1]/a[4]);
        JointMatrix joints[LARA_JOINTS];
        lara_pose_between(tr3_model(level,0),frame,stride,(GLfloat)(hand[i][1]%a[4])/a[4],joints);
        for(unsigned axis=0;axis<3;axis++)
            if(fabs(joints[13][12+axis]-hand[i][axis+2])>1.1){
                fprintf(stderr,"Home hand pose %d axis %u measured %.2f expected %d\n",hand[i][0],axis,joints[13][12+axis],hand[i][axis+2]);
                return 0;
            }
    }
    if(!home_course_test(w,h) || !tr3_home_init(&home,level))return 0;
    /* Per-tick traces from tomb3.exe 43e800 and 4198fc on the owned HOUSE.TR2. */
    const HomeInputSpan walk[]={{0,2},{129,485},{0,48},{4,26},{0,48},{129,250}};
    /* Music is now dispatched by the real floor-trigger interpreter. Exercise
       it with the world enabled, separately from the static movement oracle. */
    if(!tr3_home_enable_world(&home))return 0;
    home_trace(walk,sizeof walk/sizeof *walk);
    if(!home_cue_seen || home.room!=9){fprintf(stderr,"Home live music route cue %d room %d\n",home_cue_seen,home.room);return 0;}
    if(!tr3_home_init(&home,level))return 0;
    uint32_t walk_hash=home_trace(walk,sizeof walk/sizeof *walk);
    if(walk_hash!=0x88b13202u || !home_cue_seen || home.room!=9){fprintf(stderr,"Home walk hash %08x cue %d room %d\n",walk_hash,home_cue_seen,home.room);return 0;}
    tr3_title_draw(w,h);
    tr3_title_tick(TOMB_RING_BACK);if(home_phase!=HOME_INVENTORY)return 0;
    for(int i=0;i<32;i++)tr3_title_tick(0);
    tr3_title_tick(32);if(home_phase!=HOME_OPTIONS)return 0;
    for(int i=0;i<32;i++)tr3_title_tick(0);
    tr3_title_tick(TOMB_RING_SELECT);if(home_phase!=HOME_PASSPORT)return 0;
    for(int i=0;i<32;i++)tr3_title_tick(0);
    tr3_title_draw(w,h);
    tr3_title_tick(TOMB_RING_RIGHT);tr3_title_tick(TOMB_RING_SELECT);if(home_phase!=HOME_TITLE)return 0;
    if(!home_test_enter())return 0;
    if(!tr3_home_init(&home,level))return 0;
    tr3_title_draw(w,h);
    const HomeInputSpan run[]={{0,2},{1,75},{0,48},{8,45},{0,48},{9,30},{0,48}};
    if(home_trace(run,sizeof run/sizeof *run)!=0x823730a6u || !home_ground_tests())return 0;
    /* Finish the hidden capture on the reported indoor climbing frame. */
    if(!tr3_home_init(&home,level))return 0;
    home.x=15872;home.y=2560;home.z=22638;home.room=45;home.yaw=-32768;
    for(int i=0;i<70;i++)tr3_home_step(&home,TR3_FORWARD|TR3_ACTION);
    tr3_title_draw(w,h);
    return home.state==56 && glGetError()==GL_NO_ERROR && home_collision_tests() && home_angled_jump_tests() && home_control_sound_tests() && home_button_tests(w,h);
}


