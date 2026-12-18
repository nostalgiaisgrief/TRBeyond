/* Home uses TR3 portal clipping and the original room/object drawing passes. */
#include "tr3_visibility.h"
#include "../world/tr3_object_bounds.h"
#include "tr3_object_draw.h"
#include "../player/tr3_home_hair.h"
#include "tr3_render_interpolation.h"
#include "../ui/tr3_home_hud.h"
#include "../player/tr3_death.h"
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
#include "../effects/tr3_home_effects.h"
#include "tr3_texture_animation.h"
static TombScreenRect home_bounds[1024];
static int home_outside;
#include "../ui/tr3_level_menu.inc"
#include "../runtime/tr3_level_update.inc"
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
