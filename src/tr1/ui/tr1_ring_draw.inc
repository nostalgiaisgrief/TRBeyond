static void font_glyph(void *user,const TombTextGlyph *g) {
    (void)user;int sprite=tomb_hazard_sprite(visual,190,g->glyph,NULL);if(sprite<0)return;
    const unsigned char *p=visual->sprite_textures+16*sprite;int tile=u16(p);
    float x0=(float)(g->x+((int64_t)s16(p+8)*g->scale_x>>16)),y0=(float)(g->y+((int64_t)s16(p+10)*g->scale_y>>16));
    float x1=(float)(g->x+((int64_t)s16(p+12)*g->scale_x>>16)),y1=(float)(g->y+((int64_t)s16(p+14)*g->scale_y>>16));
    float u=p[2]/256.f,v=p[3]/256.f,du=(u16(p+4)+1)/65536.f,dv=(u16(p+6)+1)/65536.f;
    glBindTexture(GL_TEXTURE_2D,font_tiles[tile]);glBegin(GL_QUADS);
    glTexCoord2f(u,v);glVertex2f(x0,y0);glTexCoord2f(u+du,v);glVertex2f(x1,y0);
    glTexCoord2f(u+du,v+dv);glVertex2f(x1,y1);glTexCoord2f(u,v+dv);glVertex2f(x0,y1);glEnd();
}
static void text_aligned_tinted(float x,float y,const char *text,unsigned flags,float brightness) {
    double scale=ui_scale();
    TombTextStyle style={(int)x,(int)y,(int32_t)(scale*65536),(int32_t)(scale*65536),1,6,(uint16_t)flags};
    glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glColor3f(brightness,brightness,brightness);
    tomb_text_layout(text,&style,width,height,font_glyph,NULL);
    glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);
}
static void text_aligned(float x,float y,const char *text,unsigned flags){text_aligned_tinted(x,y,text,flags,1);}
#include "ui_dialog.h"
#include "preview_frontend.h"
static void inventory_tick(unsigned input) {
    ring_previous=inventory_ring;compass_previous=compass_angle;
    if(inventory_ring.motion.status==2 && inventory_ring.motion.target==13){if(backdrop_shade>32)--backdrop_shade;}else if(backdrop_shade<48)++backdrop_shade;
    if(coop_connected && objects.pickup_claims){
        int item=inventory_ring.items[inventory_ring.current].object;
        if(item!=108 && item!=109)input&=~TOMB_RING_SELECT;
    }else if(frontend_input(&input))return;
    if(!title_mode && !death_menu && !options_ring && !inventory_key_only && ((input&16 && !inventory_keys) || (input&32 && inventory_keys))){
        int owned=play.inventory.scion+play.inventory.counts[8];for(int q=0;q<8;q++)owned+=play.inventory.quest[q];
        if((inventory_keys || owned) && tomb_ring_change_begin(&inventory_ring,!inventory_keys))inventory_ring_current[inventory_keys]=inventory_ring.current;
    }
    if(!title_mode && !death_menu && !inventory_key_only && !inventory_keys && ((input&32 && !options_ring) || (input&16 && options_ring))){
        if(tomb_ring_change_begin(&inventory_ring,options_ring)){inventory_ring.motion.target=options_ring?6:3;inventory_ring_current[options_ring?2:0]=inventory_ring.current;}
    }
    if((title_mode || death_menu) && inventory_ring.motion.status==1)input&=~TOMB_RING_BACK;
    tomb_ring_tick(&inventory_ring,input);inventory_sound();
    if(inventory_ring.motion.status==3 || inventory_ring.motion.status==6){
        options_ring=inventory_ring.motion.status==3;if(options_ring)tomb_ring_init_options(&inventory_ring,2);else tomb_ring_init(&inventory_ring,&play.inventory);
        tomb_ring_change_end(&inventory_ring,!options_ring,inventory_ring_current[options_ring?2:0]);
    }inventory_selected=inventory_ring.current;
    if(inventory_ring.motion.status==4 || inventory_ring.motion.status==5){
        inventory_keys=inventory_ring.motion.status==4;
        if(inventory_keys)tomb_ring_init_keys(&inventory_ring,&play.inventory);else tomb_ring_init(&inventory_ring,&play.inventory);
        tomb_ring_change_end(&inventory_ring,inventory_keys,inventory_ring_current[inventory_keys]);inventory_selected=inventory_ring.current;
    }
    tomb_ring_compass(inventory_ring.items[0].y,play.lara.actor.yaw,&compass_angle,&compass_velocity);
    inventory_stats=inventory_ring.motion.status==8 && inventory_ring.ready && inventory_ring.items[inventory_selected].object==72;
    if(inventory_ring.motion.status!=13)return;
    if(play.shooter.mode==TOMB_MODE_VR){vr.menu_primary=1;vr.menu_open=0;xr.panel_open=0;inventory_input=0;}
    int id=inventory_ring.chosen;inventory_open=inventory_stats=0;accumulator=0;
    if(coop_connected && objects.pickup_claims){
        if(id==108 || id==109)coop_pack_request=id==108?COOP_SMALL_PACK:COOP_LARGE_PACK;
        return;
    }
    if(id==71 || id==73){frontend_execute(id);return;}
    if(title_mode || death_menu){inventory_begin();return;}
    if(play.shooter.mode==TOMB_MODE_VR && tomb_quest_slot(id)>=0){vr.selected_key=id;play.inventory.chosen=-1;return;}
    if(id>=99 && id<=102){play.requested_weapon=id==100?4:id==101?2:id==102?3:1;if(play.pistols.status==0 && !play.shooter.mode)draw_requested=1;}
    else if(tomb_inventory_use(&play.inventory,id,&play.lara.health)==1) {
        play.water.health=play.lara.health;play.movement.health=play.lara.health;
        play.sound_count=1;play.sounds[0]=(TombSoundEvent){5,116,2,play.lara.actor.x,play.lara.actor.y,play.lara.actor.z,NULL};sound_tick();play.sound_count=0;
    }
}
static void ring_item(const TombRingItem *item,const TombRingItem *previous) {
    TombModel model;TombPose pose;if(!tomb_visual_model(visual,item->object,&model) || !tomb_visual_key(visual,model.animation,(size_t)item->frame,&pose))return;
    glTranslatef(0,(float)item->yoff,(float)item->zoff);glRotatef(item->y*360.f/65536,0,1,0);glRotatef(item->x*360.f/65536,1,0,0);
    TombPose before=pose;if(ring_alpha<1)tomb_visual_key(visual,model.animation,(size_t)previous->frame,&before);
    glTranslatef((float)(before.root[0]+(pose.root[0]-before.root[0])*ring_alpha),(float)(before.root[1]+(pose.root[1]-before.root[1])*ring_alpha),(float)(before.root[2]+(pose.root[2]-before.root[2])*ring_alpha));rotate_pose(&before,&pose,0,(float)ring_alpha);
    if(item->meshes&1)draw_mesh(visual->meshes+model.mesh_start,0);
    GLfloat stack[64][16];int depth=0;
    for(unsigned j=1;j<model.mesh_count;j++) {
        const unsigned char *bone=visual->trees+4*model.tree_word+(j-1)*16;int flags=s32(bone);
        if(flags&1){if(!depth)return;glLoadMatrixf(stack[--depth]);}
        if(flags&2){if(depth>=64)return;glGetFloatv(GL_MODELVIEW_MATRIX,stack[depth++]);}
        glTranslatef((float)s32(bone+4),(float)s32(bone+8),(float)s32(bone+12));rotate_pose(&before,&pose,(int)j,(float)ring_alpha);
        if(tomb_ring_compass_bone(item->object,model.mesh_count,j))glRotatef((float)(compass_previous+tomb_word(compass_angle-compass_previous)*ring_alpha)*360.f/65536,0,1,0);
        if(item->meshes&(1u<<j))draw_mesh(visual->meshes+model.mesh_start+j,0);
    }
}
static void draw_inventory_ring(void) {
    TombVisual *saved_visual=visual;GLuint *saved_tiles=tiles;
    if(options_ring && title_visual){visual=title_visual;tiles=title_tiles;}

    TombRing sample=inventory_ring,*r=&sample;
    ring_alpha=ring_interpolate?fmax(0,fmin(1,inventory_accumulator*30)):1;
    if(ring_previous.count!=r->count)ring_alpha=1;
    for(int j=0;j<r->count;j++)if(ring_previous.items[j].object!=r->items[j].object)ring_alpha=1;
#define RING_LINEAR(field) r->field=ring_previous.field+(int)((r->field-ring_previous.field)*ring_alpha)
#define RING_ANGLE(field) r->field=tomb_word(ring_previous.field+(int)(tomb_word(r->field-ring_previous.field)*ring_alpha))
    RING_LINEAR(radius);RING_LINEAR(camera_y);RING_ANGLE(pitch);RING_ANGLE(angle);
    for(int j=0;j<r->count;j++){
        RING_ANGLE(items[j].pivot_now);RING_ANGLE(items[j].x);RING_ANGLE(items[j].y);
        RING_LINEAR(items[j].yoff);RING_LINEAR(items[j].zoff);
    }
#undef RING_LINEAR
#undef RING_ANGLE
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();double focal=tomb_preview_aspect_focal(height);
    glFrustum(-10.0*width/(2*focal),10.0*width/(2*focal),-10.0*height/(2*focal),10.0*height/(2*focal),10,20480);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();glRotatef(-r->pitch*360.f/65536,1,0,0);
    double eye[3]={0,r->camera_y,r->radius+598},target[3]={0,-96,r->radius};GLdouble view[16];
    tomb_preview_view(eye,target,view);glMultMatrixd(view);glGetDoublev(GL_MODELVIEW_MATRIX,lighting_view);
    const int32_t ring_light[3]={-1536,256,1024};model_light.divider=0x6000;tomb_light_direction(ring_light,sine_table,model_light.direction);light_in_view();
    glRotatef(r->angle*360.f/65536,0,1,0);
    glEnable(GL_DEPTH_TEST);glClear(GL_DEPTH_BUFFER_BIT);
    for(int j=0;j<r->count;j++) {
        model_light.adder=j==r->current?0x1000:0x1400;
        glPushMatrix();glRotatef(j*r->step*360.f/65536,0,1,0);glTranslatef(r->radius,0,0);
        glRotatef(90,0,1,0);glRotatef(r->items[j].pivot_now*360.f/65536,1,0,0);ring_item(r->items+j,ring_previous.items+j);glPopMatrix();
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glDisable(GL_DEPTH_TEST);glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
    visual=saved_visual;tiles=saved_tiles;
}
