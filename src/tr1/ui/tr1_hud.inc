static double ui_scale(void){
    double base=fmin(width/640.0,height/480.0);
    if(inventory_open || title_mode || (objects.progress && objects.progress->complete))return base;
    int selected=settings_detail==0?200:settings_detail==3?240:480;
    return (double)height/menu_hud_height(height,selected);
}
static void ui_text(int x,int y,const char *text,unsigned flags){double scale=ui_scale();text_aligned((float)(x*scale),(float)(y*scale),text,flags);}
typedef struct HudTextBounds { int top,right,valid; } HudTextBounds;
static void hud_text_bounds(void *user,const TombTextGlyph *g){
    HudTextBounds *b=user;int sprite=tomb_hazard_sprite(visual,190,g->glyph,NULL);if(sprite<0)return;
    const unsigned char *p=visual->sprite_textures+16*sprite;
    int top=g->y+(int)((int64_t)s16(p+10)*g->scale_y>>16);
    int right=g->x+(int)((int64_t)s16(p+12)*g->scale_x>>16);
    if(!b->valid || top<b->top)b->top=top;
    if(!b->valid || right>b->right)b->right=right;
    b->valid=1;
}
static void hud_ammo_text(const char *text){
    double scale=ui_scale();
    TombTextStyle style={0,0,(int32_t)(scale*65536),(int32_t)(scale*65536),1,6,0};
    HudTextBounds bounds={0};tomb_text_layout(text,&style,width,height,hud_text_bounds,&bounds);
    if(!bounds.valid)return;
    /* Match the health bar's six-unit outer margin, including sprite offsets.
       Text advance widths and baselines do not bound the ammo icon artwork. */
    int margin=(int)(6*scale);style.x=width-margin-bounds.right;style.y=margin-bounds.top;
    glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glColor3f(1,1,1);
    tomb_text_layout(text,&style,width,height,font_glyph,NULL);
    glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);
}
static void bar_line(void *user,int x1,int y1,int x2,int y2,int palette) {
    (void)user;double scale=ui_scale();colour((unsigned)palette,1);
    glBegin(GL_QUADS);glVertex2d(x1*scale,y1*scale);glVertex2d((x2+1)*scale,y1*scale);
    glVertex2d((x2+1)*scale,(y2+1)*scale);glVertex2d(x1*scale,(y2+1)*scale);glEnd();
}
static void pickup_icon(int object,int slot) {
    int sprite=tomb_hazard_sprite(visual,object,0,NULL);if(sprite<0)return;
    const unsigned char *p=visual->sprite_textures+16*sprite;double scale=ui_scale();
    int logical_width=(int)(width/scale),logical_height=(int)(height/scale),spacing=logical_width/10;
    double x=(logical_width-spacing-slot*(spacing*4/3))*scale,y=(logical_height-spacing)*scale;
    double factor=scale*0x3000/65536.0;
    double x0=x+s16(p+8)*factor,y0=y+s16(p+10)*factor,x1=x+s16(p+12)*factor,y1=y+s16(p+14)*factor;
    float u=p[2]/256.f,v=p[3]/256.f,du=(u16(p+4)+1)/65536.f,dv=(u16(p+6)+1)/65536.f;
    glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glColor3f(1,1,1);glBindTexture(GL_TEXTURE_2D,font_tiles[u16(p)]);
    glBegin(GL_QUADS);glTexCoord2f(u,v);glVertex2d(x0,y0);glTexCoord2f(u+du,v);glVertex2d(x1,y0);
    glTexCoord2f(u+du,v+dv);glVertex2d(x1,y1);glTexCoord2f(u,v+dv);glVertex2d(x0,y1);glEnd();
    glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
}
static void overlay(void) {
    if(vr_hand_ring() && !xr.panel_drawing)return;
    int complete=caves && objects.progress->complete;
    TombVisual *game_visual=visual;GLuint *game_tiles=tiles,*game_font=font_tiles;
    if(title_mode && title_visual){visual=title_visual;tiles=title_tiles;font_tiles=title_font_tiles;complete=0;}
    glDisable(GL_SCISSOR_TEST);glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,width,height,0,-4096,4096);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    int pause_screen=paused && !inventory_open && !title_mode && !cinema_mode && !complete;
    if(pause_screen && pause_darkness>0 && overlay_pass!=2)
        frontend_inventory_backdrop(16+(int)ceil(pause_darkness/2));
    int medipack=0;
    if(inventory_open || complete) {
        if(overlay_pass!=2 && !title_mode && !vr_hand_ring())frontend_inventory_backdrop(complete?24:backdrop_shade/2);
        if(overlay_pass!=2 && title_mode)frontend_backdrop();
        if(complete) {
            char lines[4][80];tomb_statistics(play.inventory.ticks,play.pistols.kills,play.inventory.pickups,objects.progress->secrets,tomb_level_secret_total(level_number),lines);
            if(overlay_pass!=1){ui_text(0,-50,game_level_name(level_number),TOMB_TEXT_CENTRE|TOMB_TEXT_MIDDLE);
            for(int i=0;i<4;i++)ui_text(0,-20+30*i,lines[i],TOMB_TEXT_CENTRE|TOMB_TEXT_MIDDLE);}
        } else {
            if(overlay_pass!=2 && !new_game_menu)draw_inventory_ring();
            if(overlay_pass!=1 && inventory_ring.motion.status!=0 && inventory_ring.motion.status!=13)ui_text(0,26,title_mode?"":options_ring?"OPTIONS":inventory_keys?"ITEMS":"INVENTORY",TOMB_TEXT_CENTRE);
            if(overlay_pass!=1 && !inventory_ring.rotating && inventory_ring.motion.status!=0 && inventory_ring.motion.status!=13) {
                int id=inventory_ring.items[inventory_selected].object;char amount[64];
                if(id!=71)ui_text(0,-16,frontend_name(id),TOMB_TEXT_CENTRE|TOMB_TEXT_BOTTOM);
                if(tomb_inventory_label(&play.inventory,id,amount))ui_text(64,-56,amount,TOMB_TEXT_CENTRE|TOMB_TEXT_BOTTOM);
                medipack=id==108 || id==109;
            }
        }
    }
    if(overlay_pass!=1 && inventory_open)frontend_overlay();
    if(overlay_pass!=1 && !title_mode && !complete && (!inventory_open || medipack)) {
        glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
        TombPlaytest *subject=coop_connected && objects.pickup_claims && play.lara.health<=0 && partner.lara.health>0?&partner:&play;
        tomb_hud_bar(tomb_hud_health(&subject->hud,subject->lara.health,subject->pistols.status,medipack),0,(int)(width/ui_scale()),bar_line,NULL);
        if(!inventory_open) {
            tomb_hud_bar(tomb_hud_air(subject->lara.air,subject->lara.water_status),1,(int)(width/ui_scale()),bar_line,NULL);
            /* Shotgun ammunition is stored per pellet; the HUD shows shells. */
            if((subject->weapon_type>=2 && subject->weapon_type<=4) && subject->pistols.status==4){char amount[64];int slot=subject->weapon_type==4?1:subject->weapon_type;tomb_ui_ammo(subject->inventory.ammo[slot],slot,amount);hud_ammo_text(amount);}
            for(int i=0;i<3;i++)if(subject->hud.pickup_time[i]>0)pickup_icon(subject->hud.pickup_id[i],i);
        }
    }
    if(overlay_pass!=1 && !title_mode && !cinema_mode && !complete && !inventory_open){
        const char *caption=NULL;
        if(pause_screen){if(!pause_resuming)caption="PAUSED";}
        else if(level_name_time>0 && detail_notice_time<=0 && (play.gameplay_options&TOMB_SHOW_LEVEL_NAME))
            caption=game_level_name(level_number);
        if(caption)ui_text(0,-24,caption,TOMB_TEXT_CENTRE|TOMB_TEXT_BOTTOM);
    }
    if(overlay_pass!=1 && coop_mode && !coop_connected){
        ui_text(0,-12,coop_mode==1?"Waiting for Client...":"Connecting to Host...",TOMB_TEXT_CENTRE|TOMB_TEXT_MIDDLE);
        ui_text(0,16,"Esc - Cancel",TOMB_TEXT_CENTRE|TOMB_TEXT_MIDDLE);
    }
    if(overlay_pass!=1 && !title_mode && !cinema_mode && !pause_screen && detail_notice_time>0){
        double scale=ui_scale();
        TombTextStyle style={0,0,65536,65536,1,6,TOMB_TEXT_CENTRE|TOMB_TEXT_BOTTOM};
        int text_width=tomb_text_width(detail_notice,&style);
        if(text_width>0)scale=fmin(scale,width*.9/text_width);
        style.scale_x=style.scale_y=(int32_t)(scale*65536);style.y=-(int)(24*ui_scale());
        glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glColor3f(1,1,1);
        tomb_text_layout(detail_notice,&style,width,height,font_glyph,NULL);
        glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);
    }
    if(overlay_pass!=1 && play.shooter.mode && !tomb_shooter_lock_on(&play) && play.pistols.drawn && play.lara.health>0 && !inventory_open && !title_mode && !complete){
        tomb_shooter_crosshair(width,height);
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glEnable(GL_DEPTH_TEST);
    visual=game_visual;tiles=game_tiles;font_tiles=game_font;
}
static int draw_frame_composite(int);
