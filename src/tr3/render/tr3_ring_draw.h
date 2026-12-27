/* PC 48be60 captures once on entry. The inventory upload path at
   4b2634 duplicates the blue component into red and green. */
static void inventory_backdrop(int w,int h){
    if(!inventory_captured){
        unsigned char *pixels=malloc((size_t)w*h*3);
        if(!pixels)return;
        glPixelStorei(GL_PACK_ALIGNMENT,1);
        glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels);
        for(size_t i=0;i<(size_t)w*h;i++)pixels[i]=pixels[3*i+2];
        if(!inventory_background)glGenTextures(1,&inventory_background);
        glBindTexture(GL_TEXTURE_2D,inventory_background);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glTexImage2D(GL_TEXTURE_2D,0,GL_LUMINANCE,w,h,0,GL_LUMINANCE,GL_UNSIGNED_BYTE,pixels);
        free(pixels);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        inventory_captured=1;
    }
    glViewport(0,0,w,h);glDisable(GL_SCISSOR_TEST);glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,inventory_background);glColor3f(1,1,1);
    glBegin(GL_QUADS);
    glTexCoord2i(0,0);glVertex2i(-1,-1);glTexCoord2i(1,0);glVertex2i(1,-1);
    glTexCoord2i(1,1);glVertex2i(1,1);glTexCoord2i(0,1);glVertex2i(-1,1);
    glEnd();
}
static int inventory_quantity(int object){
    int n=inventory_owned(object);
    if((object>=186 && object<=192) || object==197){
        Tr3Carry gear;tr3_home_carry(&home,&gear);
        int ammo=gear.ammo[object==197?3:object-186];
        return object==186?ammo/6:ammo;
    }
    if(object>=194 && object<=198)return n*2;
    if(object==199 || object==200 || object==203)return n;
    return n>1?n:-1;
}
static void inventory_labels(int items,int count,const int *entries){
    if(inventory_age<32 || inventory_turn || menu_return_age || inventory_motion ||
       sound_screen || c_screen || detail_screen || home_phase==HOME_RECORDS)return;
    int id=inventory_ring_id(home_phase),keys[32];
    if(home_phase==HOME_PASSPORT && home.health<=0)home_menu_text(inventory_game_labels[3],26,0);
    if(home_phase!=HOME_PASSPORT){
        home_menu_text(inventory_game_labels[id],26,0);
        if(id==1 || (!id && home_inventory_list(1,keys))){
            c_text_at(20,28,"[",0);c_text_at(620-tr3_menu_text_width("["),28,"[",0);
        }
        if(id!=1){
            c_text_at(20,465,"]",0);c_text_at(620-tr3_menu_text_width("]"),465,"]",0);
        }
    }
    if(home_phase==HOME_PASSPORT){
        if(inventory_select_age==16 && passport_pose==14+5*passport_page)
            home_menu_text(inventory_game_labels[passport_page==2?8:4+passport_page],464,0);
        return;
    }
    if(!items){home_menu_text(title_names[option_index],464,0);return;}
    if(!count)return;
    int object=home_inventory_items[entries[option_index]].object;
    home_menu_text(home_inventory_name(object),464,0);
    int n=inventory_quantity(object);
    if(n>=0){
        char quantity[24];snprintf(quantity,sizeof quantity,"%d",n);
        c_text_at(384-tr3_menu_text_width(quantity)/2,424,quantity,0);
    }
    if(object==201 || object==202){
        glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
        home_hud_bar_draw(1,home.health>0?home.health/10:0,640);
        glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);
    }
}
/* 436b0e: three Z rotations from the game clock, in 16-bit turns. */
static void inventory_watch(void){
    Tr3Statistics stats;tr3_home_statistics(&home,&stats);
    int seconds=(int)(stats.ticks/30);
    inventory_hand[1]=-(seconds%60)*1092;
    inventory_hand[2]=-(seconds%3600)*91/5;
    inventory_hand[3]=(int16_t)(-(seconds/12)*91/5);
}
static void inventory_draw(int w,int h,int full_w,int full_h){
    inventory_backdrop(w,h);
    glDepthMask(GL_TRUE);glClear(GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();
    double top=16*tan(80*PI/360)*.75;
    glFrustum(-top*full_w/full_h,top*full_w/full_h,-top,top,16,4096);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    int switching=(inventory_motion==RING_COLLAPSE || inventory_motion==RING_EXPAND) && inventory_destination!=HOME_PLAY;
    int closing=inventory_motion==RING_COLLAPSE;
    int duration=switching?24:32;
    int tick=inventory_motion?inventory_motion_tick:inventory_age;
    int radius=inventory_age==32?688:closing?688-(688/duration)*tick:(688/duration)*tick;
    int camera_y=switching?-256:-1536+40*inventory_age;
    double pitch=atan2(-96-camera_y,598);
    if(switching)pitch+=inventory_switch_direction*(closing?tick:tick-duration)*PI/96;
    glRotated(pitch*180/PI,1,0,0);glScaled(-1,-1,1);glTranslated(0,-camera_y,-radius-598);
    double old_view[16];memcpy(old_view,visual_view,sizeof old_view);
    glGetDoublev(GL_MODELVIEW_MATRIX,visual_view);
    /* RingLight 438910, expressed in ring space before the camera rotation. */
    visual_light=(Tr3LightState){
        {{16384,-16384,12288},{-16384,-16384,12288},{0,8192,12288}},
        {{3312,1664,0},{3312,3312,3312},{0,0,3072}}, {0,32,32}};
    visual_water=0;visual_mesh=1;blend_count=0;
    int entries[32],items=inventory_ring_id(home_phase)!=1;
    int count=items?home_inventory_list(home_phase==HOME_KEYS,entries):4;
    int step=count?65536/count:0;
    int yaw=-16384-step*option_index;
    if(inventory_turn)yaw-=inventory_direction*(24-inventory_turn)*(step/24);
    if(inventory_age<32)yaw+=(closing?0:32768)-tick*(32768/duration);
    glRotated(yaw*360./65536.,0,1,0);
    for(int i=0;i<count;i++){
        const Tr3TitleItem *entry=items?home_inventory_items+entries[i]:tr3_title_items+i;
        int age=inventory_selected && i==option_index?inventory_select_age:0;
        double amount=age/16.;
        glPushMatrix();glRotated(step*i*360./65536.,0,1,0);glTranslated(radius,0,0);glRotated(90,0,1,0);
        glRotated(amount*entry->pt_select*360./65536.,1,0,0);
        glTranslated(0,amount*entry->ytrans,amount*entry->ztrans);
        glRotated(inventory_spin[i]*360./65536.,0,1,0);
        glRotated((entry->x_idle+amount*(entry->x_select-entry->x_idle))*360./65536.,1,0,0);
        if(home_phase==HOME_PASSPORT && i==0)draw_passport(passport_pose);
        else{
            int frame=-1;const uint8_t *m=tr3_model(level,entry->object);
            if(entry->object==146)inventory_watch();
            if(age && inventory_use && m && tr3_u16(m+16)<level->animations.count)
                frame=tr3_u16(level->animations.data+32*tr3_u16(m+16)+16)+inventory_item_frame;
            draw_pose(entry->object,entry->object,-1,frame,entry->object==158?0x13:~0u);
        }
        glPopMatrix();
    }
    visual_blend_draw();visual_mesh=0;memcpy(visual_view,old_view,sizeof old_view);
    glDepthMask(GL_TRUE);glDisable(GL_BLEND);
    detail_present(w,h,full_w,full_h);
    if(font_base>=0 && (unsigned)font_base+110<=level->sprites.count){
        detail_ui_viewport(full_w,full_h);
        glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.1f);
        glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
        glColor3f(1,1,1);
        inventory_labels(items,count,entries);
        if(home_phase==HOME_RECORDS && !menu_return_age && inventory_select_age==16 && !inventory_spin[option_index]){
            if(!start_level)home_records_draw();
            else{
                Tr3Statistics stats;tr3_home_statistics(&home,&stats);
                home_menu_panel(316,166,282);home_menu_panel(312,0,284);
                draw_statistics_rows(stats,0);
            }
        }
        if(home_phase==HOME_OPTIONS && inventory_spin[option_index]==tr3_title_items[option_index].y_select){
            if(sound_screen && sound_age==16)sound_options_draw();
            if(c_screen && c_age==16)c_draw();
            if(detail_screen && detail_age==16)detail_draw();
        }
        glViewport(0,0,full_w,full_h);
    }
}
